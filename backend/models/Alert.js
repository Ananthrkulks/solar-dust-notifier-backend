const mongoose = require('mongoose');

const alertSchema = new mongoose.Schema({
    deviceId:   { type: String, required: true },
    soilingPct: { type: Number, required: true },
    avgRatio:   { type: Number },
    isRaining:  { type: Boolean },
    resolved:   { type: Boolean, default: false }
}, {
    timestamps: true
});

module.exports = mongoose.model('Alert', alertSchema);