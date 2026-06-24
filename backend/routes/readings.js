const router  = require('express').Router();
const ctrl    = require('../controllers/readingsController');
const apiKey  = require('../middleware/apiKey');

router.post('/',    apiKey, ctrl.create);
router.get('/',     ctrl.getRecent);
router.get('/last', ctrl.getLast);

module.exports = router;