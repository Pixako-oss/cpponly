document.addEventListener("submit", (event) => {
  const form = event.target;
  if (!(form instanceof HTMLFormElement) || !form.hasAttribute("data-live-submit")) {
    return;
  }
  event.preventDefault();
  const body = new URLSearchParams(new FormData(form));
  fetch(form.action, { method: "POST", body, headers: { "X-Live": "1" }, credentials: "same-origin" }).then((response) => {
    if (response.ok) {
      form.querySelectorAll("input[type=text], textarea").forEach((field) => { field.value = ""; });
    }
  });
});
