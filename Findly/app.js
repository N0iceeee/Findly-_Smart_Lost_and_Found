
const API_URL = "http://localhost:8080/api";

let items = [];

// LOAD ITEMS FROM C BACKEND
async function loadItems() {
    try {
        const response = await fetch(`${API_URL}/items`);

        if (!response.ok) {
            throw new Error("Unable to load items");
        }

        const data = await response.json();

        items = data.map(item => ({
            ...item,
            type: item.type.toLowerCase() === "lost" ? "Lost" : "Found",
            returned: Boolean(item.returned)
        }));

        renderAll();

    } catch (error) {
        console.error(error);
        alert("Cannot connect to Findly server. Please start the C server!");
    }
}

// ADD ITEM THROUGH C BACKEND
async function addItem(item) {
    try {
        const response = await fetch(`${API_URL}/items`, {
            method: "POST",
            headers: {
                "Content-Type": "application/x-www-form-urlencoded"
            },
            body: new URLSearchParams(item)
        });

        if (!response.ok) {
            throw new Error("Unable to add item");
        }

        await loadItems();
        alert("Your item has been reported successfully!");

    } catch (error) {
        console.error(error);
        alert("Unable to save item. Check whether the C server is running.");
    }
}

// MARK ITEM AS RETURNED
async function markReturned(id) {
    try {
        const response = await fetch(`${API_URL}/return`, {
            method: "POST",
            headers: {
                "Content-Type": "application/x-www-form-urlencoded"
            },
            body: new URLSearchParams({ id: String(id) })
        });

        if (!response.ok) {
            throw new Error("Unable to update item");
        }

        await loadItems();
        alert("Item marked as returned!");

    } catch (error) {
        console.error(error);
        alert("Could not update item.");
    }
}

// OPEN MODAL
function openModal(type) {
    document.getElementById("modal").classList.add("show");
    document.getElementById("type").value = type;

    const today = new Date();
    const localDate = new Date(
        today.getTime() - today.getTimezoneOffset() * 60000
    );

    document.getElementById("date").value =
        localDate.toISOString().split("T")[0];
}

// CLOSE MODAL
function closeModal() {
    document.getElementById("modal").classList.remove("show");
}

// CLOSE MODAL WHEN CLICKING OUTSIDE
document.getElementById("modal").addEventListener("click", function(event) {
    if (event.target === this) {
        closeModal();
    }
});

// SUBMIT REPORT FORM
document.getElementById("itemForm").addEventListener("submit", async function(event) {
    event.preventDefault();

    const item = {
        type: document.getElementById("type").value,
        name: document.getElementById("name").value.trim(),
        category: document.getElementById("category").value,
        location: document.getElementById("location").value.trim(),
        date: document.getElementById("date").value
    };

    if (!item.name || !item.category || !item.location || !item.date) {
        alert("Please fill in all the details.");
        return;
    }

    await addItem(item);

    this.reset();
    closeModal();
});

// GET CATEGORY ICON
function getIcon(category) {
    const icons = {
        Electronics: "🎧",
        Personal: "👛",
        Bottle: "🧴",
        "Books & Stationery": "📚",
        Accessories: "🎒",
        Other: "📦"
    };

    return icons[category] || "📦";
}

// DASHBOARD STATISTICS
function renderStats() {
    const lost = items.filter(
        item => item.type === "Lost" && !item.returned
    ).length;

    const found = items.filter(
        item => item.type === "Found"
    ).length;

    const returned = items.filter(
        item => item.returned
    ).length;

    document.getElementById("lostCount").textContent = lost;
    document.getElementById("foundCount").textContent = found;
    document.getElementById("returnedCount").textContent = returned;
}

// RECENT ACTIVITY
function renderRecent() {
    const container = document.getElementById("recentList");

    const recent = [...items].reverse().slice(0, 5);

    if (recent.length === 0) {
        container.innerHTML =
            '<div class="empty">No recent activity yet.</div>';
        return;
    }

    container.innerHTML = recent.map(item => `
        <div class="recent-item">
            <div class="item-icon">
                ${getIcon(item.category)}
            </div>

            <div class="recent-info">
                <h3>${escapeHTML(item.name)}</h3>
                <p>${escapeHTML(item.location)} · ${escapeHTML(item.date)}</p>
                <small>ID: ${item.id}</small>
            </div>

            <span class="status ${
                item.returned ? "returned" : item.type.toLowerCase()
            }">
                ${item.returned ? "Returned" : item.type}
            </span>
        </div>
    `).join("");
}

// DISPLAY LOST AND FOUND ITEMS WITH SEARCH AND CATEGORY FILTER
function renderItems(type, containerId) {
    const container = document.getElementById(containerId);

    const searchId = type === "Lost"
        ? "lostSearch"
        : "foundSearch";

    const categoryId = type === "Lost"
        ? "lostCategoryFilter"
        : "foundCategoryFilter";

    const searchText = document.getElementById(searchId)?.value
        .trim()
        .toLowerCase() || "";

    const selectedCategory =
        document.getElementById(categoryId)?.value || "";

    const filtered = items.filter(item => {
        const matchesType = item.type === type;

        const matchesSearch =
            item.name.toLowerCase().includes(searchText) ||
            item.location.toLowerCase().includes(searchText);

        const matchesCategory =
            selectedCategory === "" ||
            item.category === selectedCategory;

        return matchesType && matchesSearch && matchesCategory;
    });

    if (filtered.length === 0) {
        const hasItemsOfThisType = items.some(
            item => item.type === type
        );

        container.innerHTML = `
            <div class="empty">
                ${hasItemsOfThisType
                    ? "No items match your search."
                    : `No ${type.toLowerCase()} items reported yet.`}
            </div>
        `;
        return;
    }

    container.innerHTML = [...filtered].reverse().map(item => `
        <div class="item-card">

            <div class="item-card-top">
                <div class="item-icon">
                    ${getIcon(item.category)}
                </div>

                <span class="status ${
                    item.returned ? "returned" : type.toLowerCase()
                }">
                    ${item.returned ? "Returned" : type}
                </span>
            </div>

            <h3>${escapeHTML(item.name)}</h3>

            <p>Category: ${escapeHTML(item.category)}</p>
            <p>Location: ${escapeHTML(item.location)}</p>
            <p>Date: ${escapeHTML(item.date)}</p>
            <p>Item ID: ${item.id}</p>

            ${type === "Lost" && !item.returned
                ? `<button class="return-btn"
                    onclick="markReturned(${item.id})">
                    ✓ Mark as Returned
                   </button>`
                : ""
            }

        </div>
    `).join("");
}

// FIND MATCHING ITEMS
function findMatches() {
    const lostItems = items.filter(
        item => item.type === "Lost" && !item.returned
    );

    const foundItems = items.filter(
        item => item.type === "Found"
    );

    const matches = [];

    lostItems.forEach(lost => {
        foundItems.forEach(found => {
            if (
                lost.name.toLowerCase() === found.name.toLowerCase() &&
                lost.category.toLowerCase() === found.category.toLowerCase()
            ) {
                matches.push({ lost, found });
            }
        });
    });

    return matches;
}

// DISPLAY MATCHES
function renderMatches() {
    const container = document.getElementById("matchList");
    const matches = findMatches();

    if (matches.length === 0) {
        container.innerHTML = `
            <div class="empty">
                <div style="font-size:35px;margin-bottom:10px">♡</div>
                No matching items found yet.<br>
                We'll show possible matches when item details match!
            </div>
        `;
        return;
    }

    container.innerHTML = matches.map(match => `
        <div class="match-card">
            <h3>♡ Possible Match Found!</h3>

            <div class="match-details">

                <div class="match-side">
                    <strong>⌕ Lost Item</strong><br>
                    ${escapeHTML(match.lost.name)}<br>
                    ${escapeHTML(match.lost.location)}<br>
                    ${escapeHTML(match.lost.date)}
                </div>

                <div class="match-side found-side">
                    <strong>✧ Found Item</strong><br>
                    ${escapeHTML(match.found.name)}<br>
                    ${escapeHTML(match.found.location)}<br>
                    ${escapeHTML(match.found.date)}
                </div>

            </div>
        </div>
    `).join("");
}

// NAVIGATION BETWEEN PAGES
function showPage(page, button) {
    document.querySelectorAll(".page").forEach(p => {
        p.classList.remove("active-page");
    });

    document.getElementById(page).classList.add("active-page");

    document.querySelectorAll(".nav-link").forEach(b => {
        b.classList.remove("active");
    });

    if (button) {
        button.classList.add("active");
    } else {
        document.querySelectorAll(".nav-link").forEach(b => {
            if (b.getAttribute("onclick")?.includes(`'${page}'`)) {
                b.classList.add("active");
            }
        });
    }

    const headings = {
        dashboard: "Good day! ☀️",
        lost: "Lost Items",
        found: "Found Items",
        matches: "Matching Items"
    };

    document.getElementById("pageHeading").textContent =
        headings[page] || "Findly";

    renderAll();
}

// SAFE HTML DISPLAY
function escapeHTML(value) {
    return String(value).replace(/[&<>"']/g, char => ({
        "&": "&amp;",
        "<": "&lt;",
        ">": "&gt;",
        '"': "&quot;",
        "'": "&#39;"
    })[char]);
}

// RENDER EVERYTHING
function renderAll() {
    renderStats();
    renderRecent();
    renderItems("Lost", "lostList");
    renderItems("Found", "foundList");
    renderMatches();
}

// SEARCH AND CATEGORY FILTERS
document.getElementById("lostSearch")?.addEventListener("input", function() {
    renderItems("Lost", "lostList");
});

document.getElementById("lostCategoryFilter")?.addEventListener("change", function() {
    renderItems("Lost", "lostList");
});

document.getElementById("foundSearch")?.addEventListener("input", function() {
    renderItems("Found", "foundList");
});

document.getElementById("foundCategoryFilter")?.addEventListener("change", function() {
    renderItems("Found", "foundList");
});

// START APPLICATION
loadItems();
