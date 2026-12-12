// iOS can ignore viewport zoom limits. Cancel its zoom gestures without
// consuming the individual touches used for swimming and actions.
if (navigator.maxTouchPoints > 0 || matchMedia('(pointer: coarse)').matches) {
  const cancel = {capture: true, passive: false};
  for (const type of ['gesturestart', 'gesturechange', 'dblclick']) {
    document.addEventListener(type, event => event.preventDefault(), cancel);
  }

  // WebKit can recognize a smart zoom from two single touches without
  // sending a gesturestart or dblclick. Cancel the second tap at release.
  let start, last;
  const reset = () => { start = last = undefined; };
  const distance = (a, b) => Math.hypot(a.clientX - b.clientX, a.clientY - b.clientY);
  const observe = {capture: true, passive: true};
  document.addEventListener('touchstart', event => {
    if (event.touches.length !== 1) return reset();
    start = event.touches[0];
  }, observe);
  document.addEventListener('touchmove', event => {
    if (event.touches.length !== 1 || (start && distance(start, event.touches[0]) > 14)) reset();
  }, observe);
  document.addEventListener('touchcancel', reset, observe);
  document.addEventListener('touchend', event => {
    const point = event.changedTouches[0];
    if (!start || event.touches.length || distance(start, point) > 14) return reset();
    start = undefined;
    // Menu controls need native clicks. Gameplay actions use pointerdown
    // and pointerup, so canceling the browser default preserves every press.
    if (event.target.closest?.('a,button:not([data-action]),input,select,label,video')) return reset();
    if (last && event.timeStamp - last.time < 400 && distance(point, last) < 48 && event.cancelable) {
      event.preventDefault();
    }
    last = {time: event.timeStamp, clientX: point.clientX, clientY: point.clientY};
  }, cancel);
}
