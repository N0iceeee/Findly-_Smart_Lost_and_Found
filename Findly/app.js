const API_URL = "https://findly-backend-smk3.onrender.com/api";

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

// DISPLAY LOST AND FOUND ITEMS WITH SEARCH AND FILTERS
function renderItems(type, containerId) {
    const container = document.getElementById(containerId);

    const searchId = type === "Lost"
        ? "lostSearch"
        : "foundSearch";

    const categoryId = type === "Lost"
        ? "lostCategoryFilter"
        : "foundCategoryFilter";

    const countId = type === "Lost"
        ? "lostResultsCount"
        : "foundResultsCount";

    const searchText = document.getElementById(searchId)
        .value.trim().toLowerCase();

    const selectedCategory =
        document.getElementById(categoryId).value;

    const filtered = items.filter(item => {

        const matchesType = item.type === type;

        const searchableText = [
            item.name,
            item.location,
            item.category
        ].join(" ").toLowerCase();

        const matchesSearch = searchableText.includes(searchText);

        const matchesCategory =
            selectedCategory === "" ||
            item.category === selectedCategory;

        return matchesType && matchesSearch && matchesCategory;
    });

    document.getElementById(countId).textContent =
        `Showing ${filtered.length} of ${items.filter(item => item.type === type).length} ${type.toLowerCase()} items`;

    if (filtered.length === 0) {
        const hasItemsOfThisType = items.some(
            item => item.type === type
        );

        container.innerHTML = `
            <div class="empty">
                <div class="empty-icon">♡</div>
                ${hasItemsOfThisType
                    ? "No items match your search. Try changing your filters."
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

// RESET LOST OR FOUND FILTERS
function clearFilters(type) {
    const searchId = type === "Lost"
        ? "lostSearch"
        : "foundSearch";

    const categoryId = type === "Lost"
        ? "lostCategoryFilter"
        : "foundCategoryFilter";

    document.getElementById(searchId).value = "";
    document.getElementById(categoryId).value = "";

    renderItems(
        type,
        type === "Lost" ? "lostList" : "foundList"
    );
}

// CALCULATE HOW SIMILAR TWO ITEM NAMES ARE
function getNameScore(name1, name2) {
    const first = name1.toLowerCase()
        .replace(/[^a-z0-9\s]/g, " ").trim();

    const second = name2.toLowerCase()
        .replace(/[^a-z0-9\s]/g, " ").trim();

    if (first === second) return 40;

    if (first.includes(second) || second.includes(first)) {
        return 32;
    }

    const firstWords = [...new Set(
        first.split(/\s+/).filter(Boolean)
    )];

    const secondWords = [...new Set(
        second.split(/\s+/).filter(Boolean)
    )];

    const commonWords = firstWords.filter(
        word => secondWords.includes(word)
    );

    if (commonWords.length === 0) return 0;

    const similarity = (2 * commonWords.length) /
        (firstWords.length + secondWords.length);

    return Math.round(40 * similarity);
}

// CALCULATE MATCH SCORE OUT OF 100
function calculateMatchScore(lost, found) {
    let score = 0;

    const nameScore = getNameScore(lost.name, found.name);
    score += nameScore;

    const sameCategory =
        lost.category.toLowerCase() === found.category.toLowerCase();

    if (sameCategory) score += 30;

    const sameLocation =
        lost.location.trim().toLowerCase() ===
        found.location.trim().toLowerCase();

    if (sameLocation) score += 20;

    const sameDate = lost.date === found.date;

    if (sameDate) score += 10;

    return {
        score,
        nameScore,
        sameCategory,
        sameLocation,
        sameDate
    };
}

// FIND AND RANK POSSIBLE MATCHES
function findMatches() {
    const lostItems = items.filter(
        item => item.type === "Lost" && !item.returned
    );

    const foundItems = items.filter(
        item => item.type === "Found" && !item.returned
    );

    const matches = [];

    lostItems.forEach(lost => {
        foundItems.forEach(found => {

            const result = calculateMatchScore(lost, found);

            if (result.nameScore > 0 && result.score >= 50) {
                matches.push({
                    lost,
                    found,
                    ...result
                });
            }

        });
    });

    return matches.sort((a, b) => b.score - a.score);
}

// GET MATCH STRENGTH
function getMatchStrength(score) {
    if (score >= 80) return "strong";
    if (score >= 65) return "good";
    return "possible";
}

// DISPLAY MATCHES WITH SEARCH AND SCORE FILTERS
function renderMatches() {
    const container = document.getElementById("matchList");

    const searchText = document.getElementById("matchSearch")
        .value.trim().toLowerCase();

    const selectedStrength =
        document.getElementById("matchStrengthFilter").value;

    const allMatches = findMatches();

    const filteredMatches = allMatches.filter(match => {

        const searchableText = [
            match.lost.name,
            match.lost.location,
            match.lost.category,
            match.found.name,
            match.found.location,
            match.found.category
        ].join(" ").toLowerCase();

        const matchesSearch = searchableText.includes(searchText);

        const strength = getMatchStrength(match.score);

        const matchesStrength =
            selectedStrength === "" ||
            strength === selectedStrength;

        return matchesSearch && matchesStrength;
    });

    document.getElementById("matchResultsCount").textContent =
        `Showing ${filteredMatches.length} of ${allMatches.length} possible matches`;

    if (allMatches.length === 0) {
        container.innerHTML = `
            <div class="empty">
                <div class="empty-icon">♡</div>
                No matching items found yet.<br>
                Findly will show possible matches when item details are similar!
            </div>
        `;
        return;
    }

    if (filteredMatches.length === 0) {
        container.innerHTML = `
            <div class="empty">
                <div class="empty-icon">⌕</div>
                No matches found for these filters.<br>
                Try changing your search or match strength.
            </div>
        `;
        return;
    }

    container.innerHTML = filteredMatches.map(match => {

        const strength = getMatchStrength(match.score);

        const strengthLabel = {
            strong: "Strong Match",
            good: "Good Match",
            possible: "Possible Match"
        };

        return `
            <div class="match-card">

                <div class="match-card-top">
                    <h3>♡ ${strengthLabel[strength]}</h3>

                    <span class="match-score ${strength}">
                        ${match.score}% Match
                    </span>
                </div>

                <div class="match-progress">
                    <div class="match-progress-fill ${strength}"
                        style="width: ${match.score}%">
                    </div>
                </div>

                <div class="match-details">

                    <div class="match-side">
                        <strong>⌕ Lost Item</strong><br>

                        ${escapeHTML(match.lost.name)}<br>
                        Location: ${escapeHTML(match.lost.location)}<br>
                        Date: ${escapeHTML(match.lost.date)}

                        <div class="match-category">
                            Category: ${escapeHTML(match.lost.category)}
                        </div>
                    </div>

                    <div class="match-side found-side">
                        <strong>✧ Found Item</strong><br>

                        ${escapeHTML(match.found.name)}<br>
                        Location: ${escapeHTML(match.found.location)}<br>
                        Date: ${escapeHTML(match.found.date)}

                        <div class="match-category">
                            Category: ${escapeHTML(match.found.category)}
                        </div>
                    </div>

                </div>

                <div class="match-breakdown">
                    <strong>Match breakdown</strong><br>

                    Name: ${match.nameScore}/40 ·
                    Category: ${match.sameCategory ? "30/30" : "0/30"} ·
                    Location: ${match.sameLocation ? "20/20" : "0/20"} ·
                    Date: ${match.sameDate ? "10/10" : "0/10"}
                </div>

                <small class="match-note">
                    Suggested match only. Please confirm that the item
                    is actually the same before arranging its return.
                </small>

            </div>
        `;
    }).join("");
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

// LOST SEARCH AND FILTER
document.getElementById("lostSearch").addEventListener("input", function() {
    renderItems("Lost", "lostList");
});

document.getElementById("lostCategoryFilter").addEventListener("change", function() {
    renderItems("Lost", "lostList");
});

// FOUND SEARCH AND FILTER
document.getElementById("foundSearch").addEventListener("input", function() {
    renderItems("Found", "foundList");
});

document.getElementById("foundCategoryFilter").addEventListener("change", function() {
    renderItems("Found", "foundList");
});

// MATCH SEARCH AND FILTER
document.getElementById("matchSearch").addEventListener("input", function() {
    renderMatches();
});

document.getElementById("matchStrengthFilter").addEventListener("change", function() {
    renderMatches();
});

// START APPLICATION
loadItems();
