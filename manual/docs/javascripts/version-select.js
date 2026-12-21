/* The theme adds the version selector to the header, where it cuts off the site name.
   Move it above the left navigation; the place is reserved so that the menu does not shift. */
(function () {
  var title = document.querySelector(".md-header__title");
  var list = document.querySelector(".md-nav--primary > .md-nav__list");
  if (!title || !list) return;
  var place = document.createElement("div");
  place.className = "bmx-version";
  list.parentNode.insertBefore(place, list);
  function move() {
    var selector = title.querySelector(".md-version");
    if (!selector) return false;
    place.appendChild(selector);
    return true;
  }
  if (move()) return;
  var observer = new MutationObserver(function () {
    if (move()) observer.disconnect();
  });
  observer.observe(title, { childList: true, subtree: true });
})();
