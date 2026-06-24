const mongoose = require('mongoose');

const connect = async () => {
    try {
        // Atlas requires these options for stable connection
        await mongoose.connect(process.env.MONGODB_URI, {
            serverSelectionTimeoutMS: 10000,
            socketTimeoutMS:          45000,
        });

        const host = mongoose.connection.host;
        console.log(`[DB] Connected to MongoDB Atlas: ${host}`);
    } catch (err) {
        console.error('[DB] Connection FAILED:', err.message);
        console.error('[DB] Check your MONGODB_URI in .env');
        console.error('[DB] Check Atlas IP whitelist includes your IP');
        process.exit(1);
    }
};

// Log connection events
mongoose.connection.on('disconnected', () => {
    console.warn('[DB] MongoDB disconnected — attempting reconnect...');
});

mongoose.connection.on('reconnected', () => {
    console.log('[DB] MongoDB reconnected');
});

module.exports = { connect };