export function checkAbortSignal(signal) {
  if (signal?.aborted) throw new DOMException('The operation was aborted', 'AbortError');
}
