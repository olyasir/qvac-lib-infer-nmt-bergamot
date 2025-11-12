const path = require('bare-path');

// Try to load the addon directly
const addonPath = path.join(__dirname, 'prebuilds/linux-x64/qvac__translation-bergamot.bare');
console.log('Loading addon from:', addonPath);

try {
  const addon = require(addonPath);
  console.log('Addon loaded!');
  console.log('Addon type:', typeof addon);
  console.log('Addon keys:', Object.keys(addon));
  console.log('Addon:', addon);
} catch (error) {
  console.error('Failed to load addon:', error.message);
  console.error(error.stack);
}
