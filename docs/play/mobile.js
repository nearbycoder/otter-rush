// iOS can ignore viewport zoom limits. Cancel its zoom gestures without
// consuming the individual touches used for swimming and actions.
if (navigator.maxTouchPoints > 0 || matchMedia('(pointer: coarse)').matches) {
  for (const type of ['gesturestart', 'gesturechange']) {
    document.addEventListener(type, event => event.preventDefault(), {passive: false});
  }
}
