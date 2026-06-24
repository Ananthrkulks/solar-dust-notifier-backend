require('dotenv').config();

const express    = require('express');
const http       = require('http');
const { Server } = require('socket.io');
const cors       = require('cors');
const helmet     = require('helmet');
const morgan     = require('morgan');

const db     = require('./config/database');
const socket = require('./services/socketService');

const app    = express();
const server = http.createServer(app);

// Socket.io with CORS open for PWA on any origin
const io = new Server(server, {
    cors: {
        origin:  '*',
        methods: ['GET', 'POST']
    }
});

// Middleware
app.use(helmet());
app.use(cors());
app.use(express.json({ limit: '50kb' }));
app.use(morgan('dev'));

// Init WebSocket
socket.init(io);

// Routes
app.use('/api/readings',  require('./routes/readings'));
app.use('/api/analytics', require('./routes/analytics'));

// Health check
// ESP32-S3 and PWA both use this to verify backend is alive
app.get('/health', (_, res) => {
    res.json({
        status:    'ok',
        uptime:    Math.floor(process.uptime()),
        timestamp: new Date().toISOString(),
        db:        require('mongoose').connection.readyState === 1
                   ? 'connected' : 'disconnected'
    });
});

// 404
app.use((req, res) => {
    res.status(404).json({ error: 'Not found', path: req.path });
});

const PORT = process.env.PORT || 3001;

db.connect().then(() => {
    server.listen(PORT, '0.0.0.0', () => {
        console.log('');
        console.log('╔══════════════════════════════════════════╗');
        console.log('║    Solar Dust Notifier Backend v1.0     ║');
        console.log('╠══════════════════════════════════════════╣');
        console.log(`║  Port    : ${PORT}                            ║`);
        console.log('║  DB      : MongoDB Atlas                 ║');
        console.log(`║  Health  : http://localhost:${PORT}/health    ║`);
        console.log('╚══════════════════════════════════════════╝');
        console.log('');
        console.log('Waiting for ESP32-S3 to post readings...');
    });
});