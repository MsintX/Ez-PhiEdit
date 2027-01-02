export const abortError = () => new DOMException('The operation was aborted', 'AbortError');

export function checkAbortSignal(signal) {
  if (signal?.aborted) throw abortError();
}
