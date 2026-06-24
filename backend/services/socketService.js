let io = null;

const init = (socketServer) => {
    io = socketServer;
    io.on('connection', (socket) => {
        console.log('[Socket] PWA client connected:', socket.id);
        socket.on('disconnect', () => {
            console.log('[Socket] PWA client disconnected:', socket.id);
        });
    });
};

// Called every time ESP32 posts a reading
// PWA receives this in real time via WebSocket
const emitReading = (reading) => {
    if (io) {
        io.emit('reading', reading);
    }
};

// Called when an alert fires
const emitAlert = (alert) => {
    if (io) {
        io.emit('alert', alert);
    }
};

const getConnectedClients = () => {
    return io ? io.engine.clientsCount : 0;
};

module.exports = { init, emitReading, emitAlert, getConnectedClients };