const all = selector => [...document.querySelectorAll(selector)];

// Tabs, checkboxes and search

const tabs = all(".tabs input");
const sections = all("section");
const checkboxes = all("input[type=checkbox]");
const counts = all(".count");
const search = document.querySelector("input[type=search]");
const rows = all("[data-group]").map(element => ({
	element,
	section: element.closest("section"),
	group: element.dataset.group,
	text: (element.querySelector("summary") ?? element).textContent.replace(/\s+/g, " ").toLowerCase(),
}));

function filter() {
	const text = search.value.toLowerCase();
	const found = counts.map(() => 0);
	sections.forEach((section, index) => section.hidden = !tabs[index].checked);
	for (const row of rows) {
		if (row.section.hidden) continue;
		const matches = row.text.includes(text);
		row.element.hidden = !matches || !checkboxes[row.group].checked;
		if (matches) found[row.group]++;
	}
	counts.forEach((count, group) => count.textContent = found[group]);
}

const firstTab = document.querySelector(".bad input") ?? tabs[0];
firstTab.checked = true;
filter();
document.addEventListener("input", filter);

// A test's details stay in a <template> until it is opened: building them all
// up front makes a big report slow.

function fill(details) {
	const template = details.querySelector("template");
	template?.replaceWith(template.content);
}

all("details[open]").forEach(fill);
document.addEventListener("toggle", event => fill(event.target), true);

// Clicks

async function copyInspectCommand(button) {
	const path = decodeURIComponent(new URL(button.dataset.page, location).pathname);
	try {
		await navigator.clipboard.writeText(`./ck run --release vaev-browser -- "${path}"`);
		button.textContent = "✓ copied";
	} catch {
		button.textContent = "cannot copy";
	}
	setTimeout(() => button.textContent = "inspect", 2000);
}

const dialog = document.querySelector("dialog");

function enlarge(image) {
	const shown = image.closest(".difference") ?? image;
	dialog.style.setProperty("--ratio", image.naturalWidth / image.naturalHeight);
	dialog.replaceChildren(shown.cloneNode(true));
	dialog.showModal();
}

document.addEventListener("click", ({ target }) => {
	if (dialog.open) dialog.close();
	else if (target.matches("button")) copyInspectCommand(target);
	else if (target.matches(".details img")) enlarge(target);
});
