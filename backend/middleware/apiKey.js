module.exports = (req, res, next) => {
    const key = req.headers['x-api-key'];

    if (!key || key !== process.env.API_KEY) {
        console.warn('[Auth] Rejected request — invalid API key');
        return res.status(401).json({
            error: 'Unauthorised',
            message: 'Valid X-API-Key header required'
        });
    }
    next();
};