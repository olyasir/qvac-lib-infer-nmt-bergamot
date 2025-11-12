const path = require('bare-path');
const addonPath = path.join(__dirname, 'prebuilds/linux-x64/qvac__translation-bergamot.bare');
const addon = require(addonPath);

console.log('Testing bergamot translation addon...\n');

// Logger to capture C++ logs
const logger = {
  error: (msg) => console.log('[C++ ERROR]:', msg),
  warn: (msg) => console.log('[C++ WARN]:', msg),
  info: (msg) => console.log('[C++ INFO]:', msg),
  debug: (msg) => console.log('[C++ DEBUG]:', msg)
};

// Output callback
function onOutput(addon, event, jobId, output, error) {
  if (event === 'Output') {
    console.log('Translation result - jobId:', jobId, 'output:', output);
  } else if (event === 'Error') {
    console.log('Translation error - jobId:', jobId, 'error:', error);
  } else if (event === 'JobEnded') {
    console.log('Job ended - jobId:', jobId, 'stats:', JSON.stringify(output));
  } else {
    console.log('Event:', event, 'jobId:', jobId);
  }
}

// Helper to wait for status
async function waitForStatus(instance, targetStatus, timeout = 30000) {
  return new Promise((resolve, reject) => {
    const startTime = Date.now();

    const checkStatus = async () => {
      try {
        const currentStatus = await addon.status(instance);

        if (currentStatus === targetStatus) {
          console.log(`Status reached: ${targetStatus}`);
          resolve(currentStatus);
          return;
        }

        if (Date.now() - startTime > timeout) {
          reject(new Error(`Timeout waiting for status '${targetStatus}'. Current status: '${currentStatus}'`));
          return;
        }

        setTimeout(checkStatus, 100);
      } catch (error) {
        reject(error);
      }
    };

    checkStatus();
  });
}

async function test() {
  // Set model path
  const modelPath = '/home/olya/claude_folders/bergamot/test-models';
  console.log('Model path:', modelPath);
  console.log('Expected files:');
  console.log('  - model.enes.intgemm.alphas.bin (17MB)');
  console.log('  - vocab.enes.spm (807KB)\n');

  // Configuration
  const config = {
    beamsize: 1,
    normalize: 1.0
  };

  // Create instance with proper parameters
  console.log('Creating instance...');
  const instanceId = 0;
  const configParams = {
    path: modelPath,
    config: config,
    use_gpu: false
  };

  const instance = addon.createInstance(instanceId, configParams, onOutput, logger);
  console.log('Instance created:', instance, '\n');

  // Check initial status
  const initialStatus = await addon.status(instance);
  console.log('Initial status:', initialStatus, '\n');

  // Append text for translation
  console.log('Appending text for translation...');
  const text1 = 'Hello, how are you?';
  const text2 = 'This is a test of the bergamot translator.';

  console.log('Input text 1:', text1);
  const jobId1 = await addon.append(instance, { type: 'text', input: text1, priority: 60 });
  console.log('Job ID 1:', jobId1);

  console.log('Input text 2:', text2);
  const jobId2 = await addon.append(instance, { type: 'text', input: text2, priority: 50 });
  console.log('Job ID 2:', jobId2);

  // Signal end of job
  console.log('\nSignaling end of job...');
  await addon.append(instance, { type: 'end of job' });

  // Activate processing
  console.log('Activating translation...');
  await addon.activate(instance);

  // Wait for processing to complete
  console.log('Waiting for PROCESSING status...');
  await waitForStatus(instance, 'PROCESSING');

  console.log('Waiting for IDLE status (translation complete)...');
  await waitForStatus(instance, 'IDLE');

  console.log('\n=== Translation test completed successfully! ===\n');

  // Cleanup
  console.log('Unloading model...');
  await addon.unload(instance);
  console.log('Model unloaded');
}

test().catch((error) => {
  console.error('\n=== Test failed ===');
  console.error('Error:', error.message);
  console.error(error.stack);
  Bare.exit(1);
});
