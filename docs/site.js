'use strict';
const movie = document.querySelector('#movie');
const video = movie.querySelector('video');
const viewer = document.querySelector('#viewer');
const images = [...document.querySelectorAll('.shots a')];
let current = 0;

function displayShot(index) {
  current = (index + images.length) % images.length;
  const source = images[current];
  const screen = viewer.querySelector('img');
  screen.src = source.href;
  screen.alt = source.querySelector('img').alt;
  viewer.querySelector('span').textContent = (current + 1) + ' / ' + images.length + '   ·   ' + source.textContent;
}
function openInDialog(link, dialog, action) {
  link.addEventListener('click', event => {
    if (event.ctrlKey || event.metaKey || event.shiftKey || !dialog.showModal) return;
    event.preventDefault();
    dialog.showModal();
    action();
  });
}
document.querySelectorAll('[data-trailer]').forEach(link => {
  openInDialog(link, movie, () => {
    video.currentTime = 0;
    video.play().catch(() => video.focus());
  });
});
movie.addEventListener('close', () => video.pause());
for (const overlay of [movie, viewer]) {
  overlay.querySelector('.close').addEventListener('click', () => overlay.close());
  overlay.addEventListener('click', event => {
    if (event.target === overlay) overlay.close();
  });
}
images.forEach((link, i) => {
  link.querySelector('span').insertAdjacentHTML('beforeend','<svg aria-hidden="true"><use href="#expand"/></svg>');
  openInDialog(link, viewer, () => displayShot(i));
});
viewer.querySelectorAll('.viewer-bar button').forEach((button, i) => {
  button.addEventListener('click', () => displayShot(current + (i ? 1 : -1)));
});
viewer.addEventListener('keydown', event => {
  if (event.key === 'ArrowRight') displayShot(current + 1);
  if (event.key === 'ArrowLeft') displayShot(current - 1);
});
let touchX;
viewer.addEventListener('touchstart', event => { touchX = event.touches[0].clientX; }, {passive:true});
viewer.addEventListener('touchend', event => {
  const distance = event.changedTouches[0].clientX - touchX;
  if (Math.abs(distance) > 55) displayShot(current - Math.sign(distance));
});
const controls = [...document.querySelectorAll('dd')];
const schemes = [
  controls.map(node => node.textContent),
  ['Left stick', 'X or RT', 'A', 'B or LT', 'RB', 'Y', 'Menu'],
  ['Drag on the left', 'Tap Dash', 'Tap Jump', 'Hold Dive', 'Tap Block', 'Tap View', 'Tap Pause']
];
const buttons = document.querySelectorAll('.toggles button');
buttons.forEach((button, index) => button.addEventListener('click', () => {
  buttons.forEach(current => current.setAttribute('aria-pressed', String(current === button)));
  controls.forEach((field, i) => {field.textContent = schemes[index][i];});
}));
