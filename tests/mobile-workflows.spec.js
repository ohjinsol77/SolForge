const { test, expect } = require("@playwright/test");
const base = process.env.SOLFORGE_TEST_URL || "http://localhost:4173";

test.use({ viewport: { width: 360, height: 780 }, isMobile: true });
for (const lang of ["ko", "en"]) {
  test("mobile tool workflows " + lang, async ({ page }) => {
    test.setTimeout(90000);
    await page.route("**/*", route => route.request().url().startsWith(base) ? route.continue() : route.abort());
    const open = async slug => {
      await page.goto(base + "/" + lang + "/tools/" + slug + ".html");
      expect(await page.evaluate(() => document.documentElement.scrollWidth)).toBeLessThanOrEqual(360);
    };
    await open("mouse-accuracy");
    await expect(page.locator("#accuracyTarget")).toBeHidden();
    await page.click("#accuracyArena");
    await expect(page.locator("#accuracyStats")).toBeEmpty();
    await page.click("#startMouseAccuracy");
    await page.click("#accuracyTarget");
    await expect(page.locator("#accuracyStats")).toContainText("100%");
    await open("memory-test");
    await expect(page.locator("[data-memory]")).toHaveText(["1", "2", "3", "4"]);
    await open("base64-tool");
    await expect(page.locator("#base64FileDownload")).toHaveAttribute("hidden", "");
    await open("date-difference");
    for (const id of ["#lifeDiffStart", "#lifeDiffEnd"]) await page.fill(id, "2024-02-29");
    await page.check("#lifeDiffInclude");
    await expect(page.locator("#lifeDiffResult .result-main strong")).toHaveText(/^1\D/);
    await expect(page.locator("#lifeDiffResult .result-main span")).toHaveText(/같은 날짜|same date/i);
    await page.fill("#lifeDiffStart", "");
    await expect(page.locator("#lifeDiffResult .error-result")).toBeVisible();
    await open("date-move");
    await page.fill("#lifeMoveAmount", "-1");
    await expect(page.locator("#lifeMoveResult .error-result")).toBeVisible();
    await open("unit-tool");
    await page.fill("#unitValue", "");
    await expect(page.locator("#unitResult .error-result")).toBeVisible();
    await page.fill("#unitValue", "0");
    await expect(page.locator("#unitResult strong")).toHaveText(/^0 /);
    await open("number-format");
    await page.fill("#numberFormatInput", "9007199254740993");
    await expect(page.locator("#numberFormatOutput")).toHaveValue("9,007,199,254,740,993");
    await open("timestamp-tool");
    await page.fill("#timestampInput", "1234");
    await page.selectOption("#timestampUnit", "ms");
    await expect(page.locator("#timestampResult")).toContainText("1970-01-01T00:00:01.234Z");
    await expect(page.locator("#timestampDateInput")).toHaveValue(/:01\.234$/);
    await page.selectOption("#timestampUnit", "s");
    await page.fill("#timestampInput", "1.001");
    await expect(page.locator("#timestampResult")).toContainText("1970-01-01T00:00:01.001Z");
    await page.fill("#timestampInput", "");
    await expect(page.locator("#timestampDateInput")).toHaveValue("");
    await expect(page.locator("#timestampResult .error-result")).toBeVisible();
  });
}
for (const lang of ["ko", "en"]) {
  test("search keyboard and category filters " + lang, async ({ page }) => {
    await page.route("**/*", route => route.request().url().startsWith(base) ? route.continue() : route.abort());
    await page.route("**/api/menu-config", async route => {
      await new Promise(resolve => setTimeout(resolve, 500));
      await route.fulfill({ json: { admin: false, visibility: {} } });
    });
    for (const path of ["index.html", "tools/all.html"]) {
      await page.goto(base + "/" + lang + "/" + path);
      const input = page.locator("#toolSearch");
      await input.fill("JSON");
      await expect(page.locator("#toolSuggestions")).toBeVisible();
      await input.press("ArrowDown");
      const selected = page.locator('#toolSuggestions a[aria-selected="true"]');
      await expect(selected).toHaveCount(1);
      await input.press("Escape");
      await expect(input).toHaveValue("JSON");
      await expect(page.locator("#toolSuggestions")).toBeHidden();
      if (path === "tools/all.html") {
        await page.click('[data-tool-filter="developer"]');
        await expect(input).toHaveValue("JSON");
        await expect(page.locator('[data-tool-card]:visible').first()).toBeVisible();
      }
      await input.fill("json");
      await input.press("ArrowUp");
      await expect(selected).toHaveCount(1);
      const href = await selected.evaluate(a => a.href);
      await input.press("Enter");
      await expect(page).toHaveURL(href);
    }
  });
}

for (const lang of ["ko", "en"]) {
  test("file conversion, dates and exchange fallback " + lang, async ({ page }) => {
    test.setTimeout(90000);
    const open = slug => page.goto(base + "/" + lang + "/tools/" + slug + ".html");
    const rates = Object.fromEntries("KRW USD JPY CNY GBP CAD AUD HKD SGD THB PHP IDR MYR CHF NZD".split(" ").map(code => [code, 1]));
    rates.KRW = 1500;
    let incomplete = false;
    await page.route("**/*", route => {
      const url = route.request().url();
      if (url.startsWith("https://api.frankfurter.dev/")) {
        return route.fulfill({ json: { base: "EUR", date: "2026-01-05", rates: incomplete ? { USD: 0 } : rates } });
      }
      return url.startsWith(base) || url.startsWith("blob:") ? route.continue() : route.abort();
    });
    await open("exchange-rates");
    await page.selectOption("#exchangeBase", "USD");
    await page.selectOption("#exchangeTarget", "KRW");
    const amount = page.locator("#exchangeAmount");
    await amount.fill("2");
    await expect(page.locator("#exchangeConvertedAmount")).toHaveText("3,000 KRW");
    for (const invalid of ["", "-1"]) {
      await amount.fill(invalid);
      await expect(page.locator("#exchangeConvertedAmount")).toHaveText("-");
      await expect(page.locator("#exchangeCopy")).toBeDisabled();
      expect(new URL(page.url()).searchParams.has("amount")).toBe(false);
    }
    await amount.fill("0");
    await expect(page.locator("#exchangeStatus")).toHaveClass(/\bvalid\b/);
    await expect(page.locator("#exchangeCopy")).toBeEnabled();
    incomplete = true;
    await page.click("#exchangeRefresh");
    await expect(page.locator("#exchangeStatus")).toHaveClass(/invalid/);
    await amount.fill("3");
    await expect(page.locator("#exchangeConvertedAmount")).toHaveText("4,500 KRW");
    await expect(page.locator("#exchangeStatus")).toHaveClass(/invalid/);

    await open("age-calculator");
    await page.fill("#lifeBirthDate", "2025-01-31");
    await page.fill("#lifeAgeTarget", "2025-03-01");
    expect((await page.locator("#lifeAgeResult .result-main span").innerText()).match(/\d+/g)).toEqual(["0", "1", "1"]);
    await page.fill("#lifeBirthDate", "");
    await expect(page.locator("#lifeAgeResult .error-result")).toBeVisible();
    await open("anniversary");
    await page.fill("#lifeAnniversaryCustom", "0");
    await expect(page.locator("#lifeAnniversaryResult .error-result")).toBeVisible();
    await open("solar-to-lunar");
    await page.fill("#solarDateInput", "");
    await expect(page.locator("#solarToLunarResult .error-result")).toBeVisible();

    await open("checksum-tool");
    await page.setInputFiles("#checksumFile", { name: "abc.txt", mimeType: "text/plain", buffer: Buffer.from("abc") });
    await expect(page.locator("#checksumResult")).toContainText(/ba7816bf8f01cfea414140de5dae2223/i);
    await page.setInputFiles("#checksumFile", []);
    await expect(page.locator("#checksumResult")).toBeEmpty();

    await open("image-tool");
    const url = await page.evaluate(() => {
      const canvas = document.createElement("canvas");
      canvas.width = 240;
      canvas.height = 120;
      return canvas.toDataURL();
    });
    await page.setInputFiles("#imageFile", { name: "test.png", mimeType: "image/png", buffer: Buffer.from(url.split(",")[1], "base64") });
    await page.fill("#imageMaxSize", "120");
    await page.selectOption("#imageFormat", "image/png");
    await expect(page.locator("#imageQuality")).toBeDisabled();
    await page.click("#processImage");
    await expect(page.locator("#imageStats")).toContainText("120 × 60px");
    const encoded = await page.locator("#imageDataUrl").inputValue();
    expect(encoded).toMatch(/^data:image\/png;base64,/);
    const bytes = await page.locator("#imageDownload").evaluate(async a => Array.from(new Uint8Array(await (await fetch(a.href)).arrayBuffer())));
    expect(Buffer.from(bytes).toString("base64")).toBe(encoded.split(",")[1]);
    await page.selectOption("#imageFormat", "image/jpeg");
    await expect(page.locator("#imageResult")).toBeHidden();
    await expect(page.locator("#imageDownload")).not.toHaveAttribute("href");
    await expect(page.locator("#imageDataUrl")).toHaveValue("");
    await page.fill("#imageMaxSize", "9000");
    await page.click("#processImage");
    await expect(page.locator("#imageMaxSize:invalid")).toHaveCount(1);
  });
}

for (const lang of ["ko", "en"]) {
  test("focused panels and real conversion outputs " + lang, async ({ page }) => {
    test.setTimeout(120000);
    const errors = [];
    page.on("pageerror", error => errors.push(error.message));
    await page.route("**/*", route => route.request().url().startsWith(base) ? route.continue() : route.abort());
    await page.route("https://ads-partners.coupang.com/g.js", route => route.fulfill({
      contentType: "application/javascript", body: "window.PartnersCoupang={G:class {}};"
    }));
    const open = async slug => {
      await page.goto(base + "/" + lang + "/tools/" + slug + ".html");
      await expect(page.locator("#tool-workspace")).toBeVisible();
    };
    for (const name of ["clock", "color", "image", "memo", "pomodoro", "timer"]) {
      await open("pip-" + name);
      await expect(page.locator("[data-open-pip]")).toBeVisible();
      if (name === "clock") await expect(page.locator("#pipClockTime")).not.toHaveText("--:--:--");
      if (name === "color") {
        await page.fill("#pipColorInput", "#ff00aa");
        await expect(page.locator("#tool-workspace")).toContainText(/#ff00aa/i);
      }
      if (name === "memo") {
        await page.fill("#pipMemoTitle", "Memo 123");
        await page.fill("#pipMemoBody", "Test");
        await page.click("#pipSaveMemo");
        await page.reload();
        await expect(page.locator("#pipMemoBody")).toHaveValue("Test");
      }
      if (name === "pomodoro") {
        await page.click("#pipPomodoroStart");
        await expect(page.locator("#pipPomodoroDisplay")).not.toHaveText("25:00");
      }
      if (name === "timer") {
        await page.fill("#pipTimerMinutes", "0");
        await page.fill("#pipTimerSeconds", "5");
        await page.click("#pipTimerStart");
        await expect(page.locator("#pipTimerDisplay")).toHaveText(/00:0[1-4]/);
      }
    }
    await open("url-parser");
    await page.fill("#urlParserInput", "https://example.org/?a=1&a=2&name=%ED%95%9C");
    await page.click("#parseUrl");
    await expect(page.locator("#getUrlParameterRows tr")).toHaveCount(3);
    expect(JSON.parse(await page.locator("#getUrlJsonOutput").inputValue())).toEqual({a:["1","2"],name:"한"});
    await open("time-tool");
    for (const [input, result] of [["timeStart","timeDiffResult"], ["timeBase","timeMoveResult"], ["workStart","workResult"], ["timeConvertValue","timeConvertResult"]]) {
      await page.fill("#" + input, "");
      await expect(page.locator("#" + result + " .error-result")).toBeVisible();
    }
    await open("ram-latency");
    await page.fill("#ramMt", "0");
    await expect(page.locator("#ramMt")).toHaveAttribute("aria-invalid", "true");
    await page.fill("#ramMt", "3200");
    await page.fill("#ramCl", "16");
    await expect(page.locator("#ramResult")).toContainText("10 ns");
    await open("qr-barcode-tool");
    await page.fill("#codeValue", "SolForge-2026");
    await page.click("#generateCodeImage");
    const png = await page.locator("#codeCanvas").evaluate(c => c.toDataURL().split(",")[1]);
    await page.addInitScript(() => { delete window.BarcodeDetector; });
    await open("scanner-tool");
    await page.setInputFiles("#scannerFile", {name:"qr.png", mimeType:"image/png", buffer:Buffer.from(png,"base64")});
    await expect(page.locator("#scannerResult")).toContainText("SolForge-2026");
    await open("pip-image");
    await page.setInputFiles("#pipImageFile", {name:"qr.png", mimeType:"image/png", buffer:Buffer.from(png,"base64")});
    await expect(page.locator("#pipImageWidth")).not.toHaveValue("");
    await page.fill("#pipImageWidth", "100");
    await page.click("#pipResizeImage");
    await expect(page.locator("#pipImageCanvas")).toHaveAttribute("width", "100");
    await expect(page.locator("#pipImageDownload")).toHaveAttribute("href", /^blob:/);
    await page.fill("#pipImageWidth", "150");
    await expect(page.locator("#pipImageDownload")).not.toHaveAttribute("href");
    expect(errors).toEqual([]);
  });
}
