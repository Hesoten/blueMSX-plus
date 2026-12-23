/* Language switch: open the other language at the section being read. Both languages
   use the same heading ids, so the heading nearest the top of the view is enough. */
function bmxLangSwitch(link, event) {
  var top = document.querySelector(".md-header").offsetHeight + 40;
  var heads = document.querySelectorAll("article h2[id], article h3[id]");
  var hash = "";
  for (var i = 0; i < heads.length; i++) {
    if (heads[i].getBoundingClientRect().top > top) break;
    hash = "#" + heads[i].id;
  }
  link.href = link.href.split("#")[0] + hash;
  if (event.button !== 0 || event.ctrlKey || event.metaKey || event.shiftKey) return true;
  /* Go there here: the theme's own click handler would rebuild the address without the section */
  event.preventDefault();
  event.stopPropagation();
  location.href = link.href;
  return false;
}
