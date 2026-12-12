const el = id => document.getElementById(id);
const tr = (zh,en) => chinese ? zh : en;
el('lang').href = '?lang=' + tr('en','zh');
el('privacy').href += tr('#中文','#english');
const dateFormat = new Intl.DateTimeFormat(tr('zh-CN','en-US'),{month:tr('long','short'),day:'numeric',weekday:'short'});
function tick(){
  const d = new Date();
  el('hour').textContent = d.toTimeString().slice(0,5);
  el('date').textContent = dateFormat.format(d).replace('周','　周');
  setTimeout(tick,60020 - Date.now()%60000);
}
tick();
function scene(dark){
  document.body.classList.toggle('dark', dark);
  el('theme').setAttribute('aria-pressed', String(dark));
  el('switchLabel').textContent = dark ? tr('切换至清晨','Show sunrise') : tr('切换至夜晚','Show nightfall');
}
scene(false);
el('theme').onclick = () => scene(!document.body.classList.contains('dark'));

const player = el('player'), video = el('movie');
const label = el('soundLabel');
let blocked = false;
function controls(){
  label.textContent = video.error ? tr('重新加载','Retry') :
    blocked || video.paused ? tr('播放短片','Play film') :
    video.muted || !video.volume ? tr('开启声音','Sound on') : tr('静音','Mute');
}
function play(muted){
  video.muted = muted;
  blocked = false;
  video.play().catch(() => {blocked = true; controls()});
  controls();
}
function openFilm(muted){
  if(player.open) return;
  player.showModal();
  play(muted);
}
function closeFilm(){
  if(location.hash === '#film') history.replaceState(null,'',location.pathname+location.search);
  video.pause();
  player.close();
  el('watch').focus({preventScroll:true});
}
el('watch').onclick = e => {
  if(e.ctrlKey || e.metaKey || e.shiftKey || e.altKey) return;
  e.preventDefault();
  history.pushState(null,'','#film');
  openFilm(false);
};
el('listen').onclick = () => {
  if(video.error) video.load();
  if(!video.volume) video.volume = 1;
  if(video.paused || blocked) play(false);
  else video.muted = !video.muted;
};
for(const ev of ['volumechange','pause','playing','ended','error']) video.addEventListener(ev,controls);
el('closeFilm').onclick = closeFilm;
player.oncancel = e => {e.preventDefault();closeFilm()};
function route(){
  if(location.hash === '#film') openFilm(true);
  else if(player.open) closeFilm();
}
window.addEventListener('hashchange',route);
route();
