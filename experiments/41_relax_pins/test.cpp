#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include "main.cpp"
#undef main
#pragma GCC diagnostic pop

int main(int argc, char** argv) {
    if (argc != 5 || !freopen(argv[4], "r", stdin)) {
        fprintf(stderr, "usage: test SECONDS STAGE_SHARE FREE_WIDTH INSTANCE\n");
        return 2;
    }
    STAGE_SHARE = atoi(argv[2]), FREE_WIDTH = atoi(argv[3]), ALONE = 0;
    read_input();
    given_lo = lo, given_hi = hi;
    tighten();
    vector<int> order = build_order();
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    if (cost_of(order) > B) order = cheapen(order, elapsed() + 1, CHEAPEN_HEAT);
    if (cost_of(order) > B) {
        printf("%s start-over-budget\n", argv[4]);
        return 0;
    }
    const vector<int> lo0 = lo, hi0 = hi;
    const vector<vector<int>> succ0 = succ, pred0 = pred;
    const vector<char> ok0 = arc_ok;
    const int freed = set_free();
    const bool relaxed = lo != lo0 || hi != hi0 || arc_ok != ok0;
    lo = lo0, hi = hi0, arc_ok = ok0;
    TIME_LIMIT = elapsed() + atof(argv[1]);
    order = two_stages(order);
    const bool same = lo == lo0 && hi == hi0 && succ == succ0 && pred == pred0 && arc_ok == ok0;
    printf("%s freed %d relaxed %d same %d valid %d\n", argv[4], freed, relaxed, same, placed_ok(order) && cost_of(order) <= B);
}
