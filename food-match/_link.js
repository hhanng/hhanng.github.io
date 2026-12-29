// Shared by the room invite (r.html) and the friend invite (add.html).
// ?c= carries the code. #n= carries the inviter's first name: the part after # is never sent to a server.
(function () {
  var WEB = 'https://food-match-app-six.vercel.app';
  var room = document.body.dataset.kind === 'room';
  var $ = function (id) { return document.getElementById(id); };

  // Keep both strict, so a junk link can never reach the app or put odd text on the page.
  var code = (new URLSearchParams(location.search).get('c') || '').toUpperCase().replace(/[^A-Z0-9]/g, '').slice(0, 12);
  var name = (new URLSearchParams(location.hash.slice(1)).get('n') || '').replace(/[^\p{L}\p{M}\p{N}.'’ -]/gu, '').trim().slice(0, 24);

  if (!code) {
    $('head').textContent = 'This link is missing a piece';
    $('sub').textContent = 'Ask your friend to send it again.';
    $('web').remove(); $('open').remove(); $('codeline').remove();
  } else {
    if (name) {
      $('head').textContent = room ? name + ' wants your vote' : name + ' wants to eat with you';
      if (!room) $('web').textContent = 'Add ' + name;
      if (room) $('sub').textContent = 'Help pick where to eat. No app, no account.';
    }
    $('code').textContent = code;
    var path = (room ? 'room/' : 'add/') + code;
    $('web').href = WEB + '/' + path;
    $('open').href = 'supp://' + path;
    // Opening the app by itself shows an error on a phone that doesn't have it. So only do that
    // for someone who has already chosen the app here once.
    var had = false;
    try { had = localStorage.getItem('supp-app') === '1'; } catch (e) {}
    $('open').addEventListener('click', function () { try { localStorage.setItem('supp-app', '1'); } catch (e) {} });
    $('web').addEventListener('click', function () { try { localStorage.removeItem('supp-app'); } catch (e) {} });
    if (had) setTimeout(function () { location.href = 'supp://' + path; }, 350);
  }

  // A small deck that shows what Supp is. It swipes by itself until someone takes over.
  var FOOD = [['Phở', 1], ['Pizza', -1], ['Tacos', 1], ['Boba', 1], ['Ramen', -1], ['Sushi', 1]];
  var deck = $('deck'), next = 0, timer = null, still = matchMedia('(prefers-reduced-motion: reduce)').matches;
  function add() {
    var f = FOOD[next++ % FOOD.length], el = document.createElement('div');
    el.className = 'card'; el.dataset.side = f[1];
    el.innerHTML = '<i class="yes">Yes</i><i class="no">Nope</i><b></b>';
    el.querySelector('b').textContent = f[0];
    deck.prepend(el);
  }
  function lay() {
    var all = [].slice.call(deck.querySelectorAll('.card:not(.gone)')).reverse();
    all.forEach(function (el, i) { el.style.transform = 'translateY(' + i * 13 + 'px) scale(' + (1 - i * 0.06) + ')'; el.style.opacity = i > 2 ? 0 : 1; el.style.filter = i ? 'brightness(' + (1 - i * 0.22) + ')' : ''; el.classList.toggle('under', i > 1); });
    return all[0];
  }
  function lean(el, x) {
    el.style.transform = 'translateX(' + x + 'px) rotate(' + x / 14 + 'deg)';
    el.querySelector('.yes').style.opacity = Math.max(0, Math.min(1, x / 60));
    el.querySelector('.no').style.opacity = Math.max(0, Math.min(1, -x / 60));
  }
  function toss(el, side) {
    el.classList.add('gone'); lean(el, side * Math.max(420, innerWidth)); el.style.opacity = 0;
    add(); deck.offsetWidth; lay();
    setTimeout(function () { el.remove(); }, 500);
  }
  function auto() {
    var el = lay(), side = +el.dataset.side;
    lean(el, side * 64);
    timer = setTimeout(function () { toss(el, side); timer = setTimeout(auto, 1300); }, 620);
  }
  for (var i = 0; i < 4; i++) add();
  lay();
  if (!still) timer = setTimeout(auto, 1100);

  var start = null, held = null;
  deck.addEventListener('pointerdown', function (e) {
    clearTimeout(timer); held = lay(); lean(held, 0); start = e.clientX; deck.setPointerCapture(e.pointerId); held.classList.add('held');
  });
  deck.addEventListener('pointermove', function (e) { if (held) lean(held, e.clientX - start); });
  function drop(e) {
    if (!held) return;
    var x = e.clientX - start, el = held; held = null; el.classList.remove('held');
    if (Math.abs(x) > 60 && e.type === 'pointerup') toss(el, x > 0 ? 1 : -1); else { lean(el, 0); lay(); }
  }
  deck.addEventListener('pointerup', drop);
  deck.addEventListener('pointercancel', drop);
})();
