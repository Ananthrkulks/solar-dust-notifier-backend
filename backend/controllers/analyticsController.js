const { analyseDevice } = require('../services/aiAnalysis');

exports.getInsights = async (req, res) => {
    try {
        const { deviceId = 'solar_01' } = req.query;
        const insights = await analyseDevice(deviceId);
        res.json(insights);
    } catch (err) {
        console.error('[Analytics] Error:', err.message);
        res.status(500).json({ error: err.message });
    }
};