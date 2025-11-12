# @qvac/translation-bergamot

Native Bare addon for bergamot-translator, providing fast neural machine translation.

## Status

This is a work in progress. The addon structure is complete and follows the same pattern as qvac-lib-infer-nmtcpp.

## Architecture

This addon wraps the bergamot-translator library for use in Bare/Node.js applications. It follows the same structure as qvac-lib-infer-nmtcpp:

- **addon/src/addon/** - Addon template instantiation
- **addon/src/js-interface/** - JavaScript bindings (N-API)
- **addon/src/model-interface/** - C++ wrapper for bergamot-translator

## Building

### Prerequisites

- CMake 3.25+
- C++20 compiler
- vcpkg (managed by cmake-vcpkg)
- Bare runtime

### Linux Build

```bash
npm install
npm run build
```

### Android Build

TBD - Will follow the same pattern as qvac-lib-infer-nmtcpp

## Testing

### C++ Tests

```bash
npm run test:cpp
```

### JavaScript Tests

```bash
npm test
```

## Usage

```javascript
const bergamot = require('@qvac/translation-bergamot')

// Create instance
const instance = bergamot.createInstance(
  handle,
  {
    path: '/path/to/model',
    config: {
      beamSize: 1,
      normalize: false,
      maxLengthFactor: 2
    },
    use_gpu: false
  },
  (output) => {
    console.log('Translation:', output)
  },
  (status) => {
    console.log('Status:', status)
  }
)

// Activate and translate
bergamot.activate(instance)
bergamot.append(instance, 'Hello world')

// Cleanup
bergamot.destroyInstance(instance)
```

## Development

### Project Structure

```
bergamot_addon/
├── addon/
│   └── src/
│       ├── addon/          # Addon template instantiation
│       ├── js-interface/   # N-API bindings
│       └── model-interface/ # Bergamot wrapper
├── bergamot-translator/    # Submodule
├── CMakeLists.txt          # Build configuration
├── package.json            # NPM package
└── vcpkg.json              # Dependencies
```

## Next Steps

1. Test C++ level compilation
2. Implement proper bergamot configuration parsing
3. Add comprehensive error handling
4. Write unit tests
5. Add Android build support
6. Add platform-specific prebuilds

## License

Apache-2.0
