// Obtain current views after each call in case WASM memory has grown.
Module['grid'] = (p, n) => HEAPU8.slice(p, p + n);
Module['snapshot'] = () => {
  const start = Module['_mr_frame']() >>> 2;
  return HEAP32.subarray(start, start + 15 + 5 * HEAP32[start + 13] + HEAP32[start + 14]);
};
