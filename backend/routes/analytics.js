const router = require('express').Router();
const ctrl   = require('../controllers/analyticsController');

router.get('/insights', ctrl.getInsights);

module.exports = router;