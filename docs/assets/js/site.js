// SeaLaunchSim docs — tiny enhancement script
(function () {
  var path = location.pathname.split('/').pop() || 'index.html';
  document.querySelectorAll('.nav a').forEach(function (a) {
    var href = a.getAttribute('href') || '';
    if (href === path) a.classList.add('active');
  });
})();
