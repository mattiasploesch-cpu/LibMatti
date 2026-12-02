static void vulkan_submit_text(struct LIBMATTI_MC_SubmitNodeCollector *base_collector,
                               void *font, const char *text,
                               float x, float y, int color, int shadowColor,
                               int hasShadow, int seeThrough,
                               struct LIBMATTI_MC_PoseStack *poseStack, int light) {
    LIBMATTI_FML_SimpleFont *simpleFont = (LIBMATTI_FML_SimpleFont *)font;
    if (!simpleFont || !text) return;

    // Create display text objects
    LIBMATTI_FML_SimpleFont_DisplayText displayTexts[1];
    displayTexts[0].string = text;
    displayTexts[0].colour = color;

    // Draw the text using SimpleFont's rendering function
    simpleFont->DrawTexts(simpleFont, x, y, displayTexts, 1);
}