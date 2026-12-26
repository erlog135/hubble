var Observer = require('./astronomy/observer');
var Bodies = require('./astronomy/bodies');
var Events = require('./astronomy/events');
var MsgProc = require('./msgproc');
var Declination = require('./declination');
var PinPusher = require('./pinpusher');
var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var Keys = require('message_keys');
var logger = require('./logger');
var clay = new Clay(clayConfig);

var activeObserver = null;

function getClaySettings() {
  var claySettingsString = localStorage.getItem('clay-settings');
  if (!claySettingsString) {
    return {};
  }
  try {
    return JSON.parse(claySettingsString);
  } catch (e) {
    logger.log('Error parsing clay settings:', e);
    return {};
  }
}

// Handle messages from the watch - single listener for all message types
Pebble.addEventListener('appmessage', function(e) {
  var payload = e && e.payload ? e.payload : {};
  logger.log('Received payload: ' + JSON.stringify(payload));

  // Handle home summary request
  if (payload.hasOwnProperty('REQUEST_HOME_SUMMARY') || payload.hasOwnProperty(Keys.REQUEST_HOME_SUMMARY)) {
    logger.log('Received REQUEST_HOME_SUMMARY');
    if (!activeObserver) {
      logger.log('Observer not ready yet; home summary will be pushed once observer initializes');
      return;
    }
    try {
      MsgProc.sendHomeSummary(activeObserver, new Date(), getClaySettings());
    } catch (error) {
      logger.log('Error sending home summary:', error);
    }
    return;
  }

  // Try body request handler first (if observer is available)
  if (activeObserver) {
    var handled = MsgProc.registerBodyRequestHandler(function() { return activeObserver; })(payload);
    if (handled) {
      return; // Body request was handled
    }
  }

  // Handle declination request
  if (payload.hasOwnProperty("REQUEST_DECLINATION")) {
    logger.log('Received REQUEST_DECLINATION');
    
    if (!activeObserver) {
      logger.log('No active observer, cannot calculate declination');
      return;
    }
    
    try {
      var declination = Declination.getMagneticDeclination(activeObserver);
      if (declination !== null) {
        Declination.sendMagneticDeclination(declination);
      } else {
        logger.log('Failed to calculate magnetic declination');
      }
    } catch (error) {
      logger.log('Error handling declination request:', error);
    }
    return;
  }

  // Handle events refresh
  if (payload.hasOwnProperty("REQUEST_EVENTS_REFRESH")) {
    logger.log('Received REQUEST_EVENTS_REFRESH');

    if (!activeObserver) {
      logger.log('No active observer, sending error');
      Pebble.sendAppMessage(
        { 'EVENTS_REFRESHED': -1 },
        function() {
          logger.log('Sent events refresh error response');
        },
        function(err) {
          logger.log('Failed to send events refresh error: ' + JSON.stringify(err));
        }
      );
      return;
    }

    // Get current clay settings
    var claySettingsString = localStorage.getItem('clay-settings');
    var claySettings = {};
    if (claySettingsString) {
      try {
        claySettings = JSON.parse(claySettingsString);
      } catch (e) {
        logger.log('Error parsing clay settings:', e);
        Pebble.sendAppMessage(
          { 'EVENTS_REFRESHED': -1 },
          function() {
            logger.log('Sent events refresh error response');
          },
          function(err) {
            logger.log('Failed to send events refresh error: ' + JSON.stringify(err));
          }
        );
        return;
      }
    }

    try {
      // Push astronomy events and get count
      // Use midnight of current day as reference to capture all of today's events
      var today = new Date();
      today.setHours(0, 0, 0, 0);
      var eventCount = PinPusher.pushAstronomyEvents(activeObserver, today, claySettings);
      logger.log('Pushed ' + eventCount + ' events to timeline');
      Pebble.sendAppMessage(
        { 'EVENTS_REFRESHED': eventCount },
        function() {
          logger.log('Sent events refresh success response with count: ' + eventCount);
        },
        function(err) {
          logger.log('Failed to send events refresh success: ' + JSON.stringify(err));
        }
      );
    } catch (error) {
      logger.log('Error pushing events:', error);
      Pebble.sendAppMessage(
        { 'EVENTS_REFRESHED': -1 },
        function() {
          logger.log('Sent events refresh error response');
        },
        function(err) {
          logger.log('Failed to send events refresh error: ' + JSON.stringify(err));
        }
      );
    }
  }
});

Pebble.addEventListener('ready', function() {
  logger.log('PebbleKit JS ready!');

  // Get current clay settings
  var claySettingsString = localStorage.getItem('clay-settings');
  var claySettings = {};
  if (claySettingsString) {
    try {
      claySettings = JSON.parse(claySettingsString);
    } catch (e) {
      logger.log('Error parsing clay settings:', e);
    }
  }
  logger.log('Current clay settings:', JSON.stringify(claySettings));

  // PinPusher.pushTestPin();
  // PinPusher.deleteTestPin();

  Observer.initObserver().then(function(observer) {
    activeObserver = observer;
    logger.log('Observer ready (lat=' + observer.latitude +
      ', lon=' + observer.longitude + ', h=' + observer.height + ')');

    try {
      MsgProc.sendHomeSummary(activeObserver, new Date(), getClaySettings());
    } catch (err) {
      logger.log('Failed to push initial home summary: ' + err.message);
    }
  }).catch(function(err) {
    logger.log('Proceeding without observer: ' + err.message);
  });
      


});