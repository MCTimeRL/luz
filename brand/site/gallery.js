const tabs = document.querySelectorAll('button[data-image]');
const image = document.querySelector('figure img');
for (const tab of tabs) {
  tab.addEventListener('click', () => {
    for (const other of tabs) other.setAttribute('aria-pressed', String(other === tab));
    image.src = tab.dataset.image;
    image.alt = tab.innerText;
    image.parentNode.href = image.src;
  });
}
