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
    for (const path of ["index.html", "tools/all.html"]) {
      await page.goto(base + "/" + lang + "/" + path);
      const input = page.locator("#toolSearch");
      await input.fill("JSON");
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
