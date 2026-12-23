(function () {
  var REPO = "loumalouomega/gg";
  var RELEASES_URL = "https://github.com/" + REPO + "/releases";
  var API_URL = "https://api.github.com/repos/" + REPO + "/releases/latest";

  var LABELS = {
    "linux-x86_64": "Linux x86_64",
    "linux-arm64": "Linux ARM64",
    "macos-arm64": "macOS Apple Silicon",
    "windows-x86_64": "Windows x86_64"
  };

  var state = {
    tag: null,
    assets: {},
    selectedTab: detectPlatform()
  };

  function detectPlatform() {
    var ua = (navigator.userAgent || "").toLowerCase();
    var plat = (navigator.platform || "").toLowerCase();
    if (ua.indexOf("win") !== -1 || plat.indexOf("win") !== -1) {
      return "windows-x86_64";
    }
    if (ua.indexOf("mac") !== -1 || plat.indexOf("mac") !== -1) {
      return "macos-arm64";
    }
    if (ua.indexOf("aarch64") !== -1 || ua.indexOf("arm64") !== -1) {
      return "linux-arm64";
    }
    return "linux-x86_64";
  }

  function formatBytes(bytes) {
    if (!bytes || bytes <= 0) return "archive";
    return (bytes / 1024).toFixed(1) + " KB";
  }

  function latestAssetUrl(target) {
    if (target === "checksums") {
      return RELEASES_URL + "/latest/download/SHA256SUMS.txt";
    }
    if (target === "windows-x86_64") {
      return RELEASES_URL + "/latest/download/gg-windows-x86_64.zip";
    }
    return RELEASES_URL + "/latest/download/gg-" + target + ".tar.gz";
  }

  function installCommand(target) {
    if (target === "source") {
      return "git clone https://github.com/" + REPO + ".git && cd gg && make && ./gg";
    }
    var asset = state.assets[target];
    var url = (asset && asset.url) ? asset.url : latestAssetUrl(target);
    if (target === "windows-x86_64") {
      return "irm " + url + " -OutFile gg.zip; Expand-Archive gg.zip -DestinationPath . -Force; .\\gg\\gg.exe";
    }
    return "curl -fsSL " + url + " | tar -xz && ./gg/gg";
  }

  function updateInstallBox() {
    var tabs = document.querySelectorAll(".tab");
    tabs.forEach(function (tab) {
      var active = tab.getAttribute("data-target") === state.selectedTab;
      tab.classList.toggle("active", active);
      tab.setAttribute("aria-selected", active ? "true" : "false");
    });
    var cmdEl = document.getElementById("install-cmd");
    if (cmdEl) {
      cmdEl.textContent = installCommand(state.selectedTab);
    }
  }

  function updatePrimaryButton() {
    var plat = detectPlatform();
    var asset = state.assets[plat];
    var btn = document.getElementById("primary-download");
    var label = document.getElementById("primary-download-label");
    var sub = document.getElementById("primary-download-sub");

    document.querySelectorAll(".dl-card").forEach(function (card) {
      card.classList.toggle("recommended", card.getAttribute("data-platform") === plat);
    });

    if (asset && asset.url && state.tag) {
      btn.href = asset.url;
      label.textContent = "Download for " + LABELS[plat];
      sub.textContent = state.tag + " \u00b7 " + formatBytes(asset.size);
    } else {
      var ext = plat === "windows-x86_64" ? ".zip" : ".tar.gz";
      btn.href = latestAssetUrl(plat);
      label.textContent = "Download for " + LABELS[plat];
      sub.textContent = "gg-" + plat + ext;
    }
  }

  function applyRelease(data) {
    if (!data || !data.tag_name) return;
    state.tag = data.tag_name;

    var pill = document.getElementById("release-pill");
    if (pill) pill.textContent = "Release " + data.tag_name;

    var meta = document.getElementById("release-meta");
    if (meta) {
      var dateStr = data.published_at ? data.published_at.slice(0, 10) : "";
      meta.textContent =
        "Latest release " + data.tag_name +
        (dateStr ? " (published " + dateStr + ")" : "") +
        " \u2014 pre-built zero-dependency binaries.";
    }

    (data.assets || []).forEach(function (a) {
      var name = a.name || "";
      if (name.indexOf("linux-x86_64") !== -1) {
        state.assets["linux-x86_64"] = { url: a.browser_download_url, size: a.size };
      } else if (name.indexOf("linux-arm64") !== -1) {
        state.assets["linux-arm64"] = { url: a.browser_download_url, size: a.size };
      } else if (name.indexOf("macos-arm64") !== -1) {
        state.assets["macos-arm64"] = { url: a.browser_download_url, size: a.size };
      } else if (name.indexOf("windows-x86_64") !== -1) {
        state.assets["windows-x86_64"] = { url: a.browser_download_url, size: a.size };
      } else if (name === "SHA256SUMS.txt") {
        state.assets["checksums"] = { url: a.browser_download_url, size: a.size };
      }
    });

    Object.keys(state.assets).forEach(function (key) {
      var link = document.querySelector('[data-dl="' + key + '"]');
      if (link) link.href = state.assets[key].url;
      var sz = document.querySelector('[data-size="' + key + '"]');
      if (sz) sz.textContent = formatBytes(state.assets[key].size);
    });

    updatePrimaryButton();
    updateInstallBox();
  }

  document.querySelectorAll(".tab").forEach(function (tab) {
    tab.addEventListener("click", function () {
      state.selectedTab = tab.getAttribute("data-target");
      updateInstallBox();
    });
  });

  var copyBtn = document.getElementById("copy-btn");
  if (copyBtn) {
    copyBtn.addEventListener("click", function () {
      var cmd = document.getElementById("install-cmd").textContent;
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(cmd).then(function () {
          copyBtn.textContent = "Copied!";
          setTimeout(function () { copyBtn.textContent = "Copy"; }, 1600);
        });
      }
    });
  }

  updatePrimaryButton();
  updateInstallBox();

  fetch(API_URL, { headers: { Accept: "application/vnd.github+json" } })
    .then(function (res) { return res.ok ? res.json() : null; })
    .then(function (data) { if (data) applyRelease(data); })
    .catch(function () { /* Fallback links remain active */ });
})();
