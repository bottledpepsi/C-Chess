// Shared footer, inserted into every documentation page.
(function () {
    var footer = document.getElementById("footer");
    if (!footer) return;
    var year = new Date().getFullYear();
    footer.innerHTML =
        '<span class="footer-left">&copy; ' + year + ' bottledpepsi</span>' +
        '<span class="footer-right"><a href="https://www.github.com/bottledpepsi/C-Chess">Repo</a></span>';
})();