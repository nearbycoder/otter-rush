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
viewer.addEventListener('touchstart', event => {
  touchX = event.touches.length === 1 ? event.touches[0].clientX : undefined;
}, {passive:true});
viewer.addEventListener('touchend', event => {
  if (touchX === undefined) return;
  const distance = event.changedTouches[0].clientX - touchX;
  touchX = undefined;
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

// Load only the selected angle and pause whenever the playbook is off screen.
const replay = document.querySelector('.replay video');
const toggle = document.querySelector('.playclip');
const choices = [...document.querySelectorAll('[data-clip]')];
const progress = document.querySelector('.meter i');
const motion = matchMedia('(prefers-reduced-motion: reduce)');
let optedOut = motion.matches || Boolean(navigator.connection?.saveData);
let onScreen = false;
let animation;
function showProgress(){
  progress.style.transform='scaleX('+(replay.currentTime/replay.duration||0)+')';
  if(!replay.paused) animation=requestAnimationFrame(showProgress);
}
function updatePlayer(){
  const active=!replay.paused;
  toggle.querySelector('use').setAttribute('href',active?'#pause':'#play');
  toggle.setAttribute('aria-label',active?'Pause replay':'Play replay');
  cancelAnimationFrame(animation);
  showProgress();
}
function syncReplay(){
  if(optedOut || !onScreen || movie.open || viewer.open || document.hidden) replay.pause();
  else replay.play().catch(updatePlayer);
}
toggle.addEventListener('click',()=>{
  optedOut=!replay.paused;
  syncReplay();
});
choices.forEach(button=>button.addEventListener('click',()=>{
  choices.forEach(item=>item.setAttribute('aria-pressed',String(item===button)));
  const name=button.dataset.clip;
  replay.poster='images/'+name+'.webp';
  replay.setAttribute('aria-label',button.querySelector('strong').textContent+' replay');
  replay.src='media/'+name+'.mp4';
  optedOut=false;
  // On a short phone the bottom choice can scroll the film out of view.
  const bounds=replay.getBoundingClientRect();
  if(bounds.top<0 || bounds.bottom>innerHeight) {
    replay.scrollIntoView({block:'start',behavior:motion.matches?'instant':'smooth'});
  }
  syncReplay();
}));
replay.addEventListener('play',updatePlayer);
replay.addEventListener('pause',updatePlayer);
document.addEventListener('visibilitychange',syncReplay);
for(const dialog of [viewer,movie]) {
  new MutationObserver(syncReplay).observe(dialog,{attributes:true,attributeFilter:['open']});
}
new IntersectionObserver(([entry])=>{
  onScreen=entry.isIntersecting;
  syncReplay();
},{threshold:.2}).observe(replay);
motion.addEventListener('change',e=>{optedOut=e.matches;syncReplay()});
