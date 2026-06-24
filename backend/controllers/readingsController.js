const Reading = require('../models/Reading');
const Alert   = require('../models/Alert');
const {
    emitReading,
    emitAlert,
    getConnectedClients
} = require('../services/socketService');

// POST /api/readings
// Called by ESP32-S3 every reading cycle
exports.create = async (req, res) => {
    try {
        const reading = new Reading(req.body);
        await reading.save();

        // Push to all connected PWA clients via WebSocket
        emitReading(reading.toObject());

        // Create Alert document if alert fired this cycle
        if (req.body.alert && req.body.alert.fired) {
            const alert = await Alert.create({
                deviceId:   req.body.deviceId,
                soilingPct: req.body.ldr?.soilingCorrectedPct || 0,
                avgRatio:   req.body.ldr?.avgRatio || 0,
                isRaining:  req.body.rain?.isRaining || false
            });
            emitAlert(alert.toObject());
            console.log(`[Alert] Fired — device: ${req.body.deviceId}`
                      + ` soiling: ${req.body.ldr?.soilingCorrectedPct}%`);
        }

        console.log(
            `[Reading] Saved — device: ${req.body.deviceId}`
          + ` soiling: ${req.body.ldr?.soilingCorrectedPct}%`
          + ` clients: ${getConnectedClients()}`
        );

        res.status(201).json({ ok: true, id: reading._id });

    } catch (err) {
        console.error('[Readings] Save error:', err.message);
        res.status(500).json({ error: err.message });
    }
};

// GET /api/readings?deviceId=solar_01&limit=200
exports.getRecent = async (req, res) => {
    try {
        const {
            deviceId = 'solar_01',
            limit    = 200
        } = req.query;

        const readings = await Reading.find({ deviceId })
            .sort({ createdAt: -1 })
            .limit(Number(limit))
            .lean();

        res.json(readings);
    } catch (err) {
        res.status(500).json({ error: err.message });
    }
};

// GET /api/readings/last?deviceId=solar_01
exports.getLast = async (req, res) => {
    try {
        const { deviceId = 'solar_01' } = req.query;
        const reading = await Reading.findOne({ deviceId })
            .sort({ createdAt: -1 })
            .lean();
        res.json(reading || {});
    } catch (err) {
        res.status(500).json({ error: err.message });
    }
};