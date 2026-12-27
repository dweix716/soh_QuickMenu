/* Local vertices use 16 units per HUD pixel in both render paths. */
static float QM_IconScale(float displayedSize, int baseSize) {
    return displayedSize / (16.0f * baseSize);
}
/* Shared C/C++ geometry. Complementary weights keep the gap between
 * neighbours exact, including when the configured center is smaller. */
static float QM_FocusWeight(float distance) {
    if (distance >= 1.0f) return 0.0f;
    float t = 1.0f - distance;
    return t * t * (3.0f - 2.0f * t);
}
static float QM_ScrollSize(float distance, int size, int center) {
    return size + (center - size) * QM_FocusWeight(distance);
}
static float QM_ScrollDistance(float rel, int size, int center, int gap) {
    float distance = rel < 0 ? -rel : rel;
    float extra = (center - size) * 0.5f * (1.0f - QM_FocusWeight(distance));
    return rel * (size + gap) + (rel < 0 ? -extra : extra);
}
