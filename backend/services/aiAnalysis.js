const Reading = require('../models/Reading');

// Simple linear regression
// Returns slope, intercept, and R-squared
function linearRegression(xArr, yArr) {
    const n = xArr.length;
    if (n < 2) return { slope: 0, intercept: 0, rSquared: 0 };

    const sumX  = xArr.reduce((a, b) => a + b, 0);
    const sumY  = yArr.reduce((a, b) => a + b, 0);
    const sumXY = xArr.reduce((a, x, i) => a + x * yArr[i], 0);
    const sumXX = xArr.reduce((a, x) => a + x * x, 0);

    const denom = (n * sumXX - sumX * sumX);
    if (denom === 0) return { slope: 0, intercept: 0, rSquared: 0 };

    const slope     = (n * sumXY - sumX * sumY) / denom;
    const intercept = (sumY - slope * sumX) / n;

    const yMean  = sumY / n;
    const ssTot  = yArr.reduce((a, y) => a + (y - yMean) ** 2, 0);
    const ssRes  = yArr.reduce((a, y, i) => {
        const pred = slope * xArr[i] + intercept;
        return a + (y - pred) ** 2;
    }, 0);

    const rSquared = ssTot > 0 ? 1 - ssRes / ssTot : 0;
    return { slope, intercept, rSquared };
}

async function analyseDevice(deviceId) {
    // Fetch last 7 days of valid daylight readings from Atlas
    const since = new Date(Date.now() - 7 * 24 * 3600 * 1000);

    const readings = await Reading.find({
        deviceId,
        createdAt:            { $gte: since },
        'ldr.isDaylight':     true,
        'ldr.baselineValid':  true
    })
    .sort({ createdAt: 1 })
    .limit(2016)
    .lean();

    if (readings.length < 5) {
        return {
            deviceId,
            status:      'insufficient_data',
            minRequired: 5,
            current:     readings.length,
            message:     'Need at least 5 daylight readings for AI analysis'
        };
    }

    // Build time series: x = hours since first reading, y = soiling %
    const t0   = new Date(readings[0].createdAt).getTime();
    const xArr = readings.map(r =>
        (new Date(r.createdAt).getTime() - t0) / 3600000);
    const yArr = readings.map(r =>
        r.ldr ? (r.ldr.soilingCorrectedPct || 0) : 0);

    const reg               = linearRegression(xArr, yArr);
    const soilingRatePerDay = reg.slope * 24;
    const currentSoiling    = yArr[yArr.length - 1];
    const ALERT_THRESHOLD   = 25.0;

    // Predict days until alert threshold
    let daysToAlert = null;
    if (reg.slope > 0.001 && currentSoiling < ALERT_THRESHOLD) {
        const hoursToAlert = (ALERT_THRESHOLD - currentSoiling)
                           / reg.slope;
        daysToAlert = hoursToAlert / 24;
    }

    // Power loss: 0.5% per 1% soiling (empirical for crystalline silicon)
    const powerLossPct = currentSoiling * 0.5;

    return {
        deviceId,
        analysedAt:         new Date().toISOString(),
        readingsAnalysed:   readings.length,
        dataWindowDays:     7,
        currentSoilingPct:  parseFloat(currentSoiling.toFixed(2)),
        soilingRatePerDay:  parseFloat(soilingRatePerDay.toFixed(3)),
        regression: {
            slope:      parseFloat(reg.slope.toFixed(5)),
            rSquared:   parseFloat(reg.rSquared.toFixed(3)),
            quality:    reg.rSquared > 0.7 ? 'good'
                      : reg.rSquared > 0.4 ? 'moderate'
                      : 'poor'
        },
        prediction: {
            daysUntilAlert:      daysToAlert
                                 ? parseFloat(daysToAlert.toFixed(1))
                                 : null,
            cleaningRecommended: daysToAlert !== null
                                 && daysToAlert <= 2
        },
        efficiency: {
            estimatedPowerLossPct: parseFloat(powerLossPct.toFixed(2)),
            interpretation:
                powerLossPct > 10 ? 'Significant loss — clean panels now'
              : powerLossPct > 5  ? 'Moderate loss — schedule cleaning soon'
              : 'Minimal loss — panels performing well'
        }
    };
}

module.exports = { analyseDevice };