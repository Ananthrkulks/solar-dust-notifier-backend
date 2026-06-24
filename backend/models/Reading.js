const mongoose = require('mongoose');

const readingSchema = new mongoose.Schema({
    deviceId: {
        type: String,
        required: true,
        trim: true
    },
    alert: {
        type: mongoose.Schema.Types.Mixed,
        default: {}
    },
    ldr: {
        type: mongoose.Schema.Types.Mixed,
        default: {}
    },
    rain: {
        type: mongoose.Schema.Types.Mixed,
        default: {}
    },
    metadata: {
        type: mongoose.Schema.Types.Mixed,
        default: {}
    }
}, {
    timestamps: true,
    strict: false
});

module.exports = mongoose.model('Reading', readingSchema);
