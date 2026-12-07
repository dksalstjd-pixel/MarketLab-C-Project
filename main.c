#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>

#define STOCKS 7
#define DAYS 30
#define START 1000000
#define TARGET 1300000
#define NEWS_COUNT 20

// 주식 정보
typedef struct {
    int price;
    int owned;
    int history[DAYS + 1]; // 날짜별 주가
    double avg;
    double change;
} Stock;
typedef struct {
    char title[60];
    int effect[STOCKS];
    int good; // 호재 1, 악재 0
} News;
typedef struct {
    int day;
    int index;
    int count;
    int buy; // 매수 1, 매도 0
    int price;
} Trade;

Stock stock[STOCKS];
Trade history[DAYS * 3]; // 최대 90건
int tradeCount = 0; // 누적 거래 횟수
int day = 1;
int cash = START;
int todayNews = -1;
int nextNews;
int trades = 0; // 하루 거래 횟수
int cards = 0;
int prediction = -1; // 미구매 상태는 -1
int score = 0;
int goals[3] = {1020000, 1080000, TARGET};
int points[3] = {25, 35, 100};
int mission[3];
double realized = 0; // 실현손익
char names[STOCKS][20] = {"NVIDIA", "Tesla", "Apple", "Samsung", "SK Hynix", "Hyundai Motor", "Doosan Enerbility"};
int prices[STOCKS] = {260000, 340000, 280000, 85000, 220000, 240000, 65000};

News news[NEWS_COUNT] = { // 뉴스 목록
    {"AI chip competition intensifies", {-6,0,-1,-2,-2,0,0}, 0},
    {"AI chip export restrictions tighten", {-5,0,0,-2,-3,0,0}, 0},
    {"HBM demand rises", {2,0,0,0,6,0,0}, 1},
    {"Samsung expands next-generation memory", {2,0,0,5,1,0,0}, 1},
    {"Robotaxi services expand", {0,5,0,0,0,0,0}, 1},
    {"Self-driving safety concerns", {0,-5,0,0,0,0,0}, 0},
    {"Hyundai expands US investment", {0,0,0,0,0,5,0}, 1},
    {"Auto tariffs increase", {0,0,0,0,0,-5,0}, 0},
    {"New iPhone demand rises", {0,0,5,1,0,0,0}, 1},
    {"Smartphone sales recover", {0,0,4,0,0,0,0}, 1},
    {"SMR component demand rises", {0,0,0,0,0,0,6}, 1},
    {"AI memory supply shortage", {1,0,0,1,5,0,0}, 1},
    {"Chip export controls expand", {-3,0,-1,-3,-2,0,0}, 0},
    {"Interest rate hike concerns", {-3,-4,-3,-3,-3,-2,-2}, 0},
    {"Global markets rebound", {3,3,3,3,3,2,2}, 1},
    {"Global economy slows", {-4,-4,-3,-4,-4,-4,-2}, 0},
    {"Global shipping costs stabilize", {0,0,1,0,0,2,2}, 1},
    {"Global shipping disruptions", {0,0,-2,0,0,-3,-2}, 0},
    {"Tech earnings outlook improves", {4,2,3,2,3,0,0}, 1},
    {"Tech stock profit-taking", {-4,-2,-3,-2,-3,0,0}, 0}
};

void color(int c) { // 글자 색상
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

int input(void) { // 입력 검사
    int n = 0;
    int ok = scanf("%5d", &n);
    int c = getchar();
    while (c != '\n' && c != EOF) { // 남은 입력 처리
        if (c != ' ' && c != '\t' && c != '\r') {
            ok = 0;
        }
        c = getchar();
    }
    if (ok != 1) return -1;
    if (n < 0 || n > 10000) return -1;
    return n;
}

int assets(void) { // 총자산 계산
    int total = cash;
    for (int i = 0; i < STOCKS; i++) {
        int value = stock[i].price * stock[i].owned;
        total += value;
    }
    return total;
}

void next_day(void) { // 다음 날 진행
    day++;
    trades = 0; // 거래 횟수 초기화
    prediction = -1;
    todayNews = nextNews;
    do {
        nextNews = rand() % NEWS_COUNT;
    } while (nextNews == todayNews); // 뉴스 중복 방지
    // 주가 변동
    int held = 0;
    for (int i = 0; i < STOCKS; i++) {
        int old = stock[i].price;
        int newsRate = news[todayNews].effect[i];
        int randomRate = rand() % 5 - 2; // -2 ~ 2
        int rate = newsRate + randomRate;
        stock[i].price = old * (100 + rate) / 100;
        if (stock[i].price < 100) stock[i].price = 100; // 최저 주가 100원
        int difference = stock[i].price - old;
        stock[i].change = difference * 100.0 / old;
        stock[i].history[day] = stock[i].price;
        if (stock[i].owned > 0) held++;
    }
    // 미션 확인
    if (day % 10 == 0) {
        int i = day / 10 - 1;
        mission[i] = -1;
        int requiredStocks = i + 1;
        if (i == 2) requiredStocks = 0; // 30일차는 보유 종목 제한 없음
        if (assets() >= goals[i] && held >= requiredStocks) {
            mission[i] = 1;
            score += points[i];
            puts("Mission passed!");
        } else {
            puts("Mission failed.");
        }
    }
}

void forecast(void) { // 시장 전망
    if (prediction == -1) {
        if (cards == 3 || cash < 10000) {
            puts("Cannot buy a forecast.");
            return;
        }
        cash -= 10000;
        cards++;
        prediction = news[nextNews].good;
        int chance = rand() % 4;
        if (chance == 0) { // 25% 확률로 반대 결과
            if (prediction == 1) prediction = 0;
            else prediction = 1;
        }
    }
    puts("========== MARKET FORECAST ==========");
    if (prediction == 1) {
        color(12);
        puts("Tomorrow news: POSITIVE");
    } else {
        color(9);
        puts("Tomorrow news: NEGATIVE");
    }
    color(7);
    printf("Accuracy: 75%% | Cards left: %d\n", 3 - cards);
}

void trade(int buy) { // 매수, 매도
    if (trades == 3) {
        puts("Daily trading limit reached.");
        return;
    }
    printf("Stock number (1-7) > ");
    int i = input() - 1;
    if (i < 0 || i >= STOCKS) {
        puts("Invalid stock number.");
        return;
    }
    printf("Quantity > ");
    int count = input();
    if (count <= 0) {
        puts("Invalid quantity or not enough cash/shares.");
        return;
    }
    if (buy == 1) {
        int maxCount = cash / stock[i].price; // 최대 매수 수량
        if (count > maxCount) {
            puts("Invalid quantity or not enough cash/shares.");
            return;
        }
    } else {
        if (count > stock[i].owned) {
            puts("Invalid quantity or not enough cash/shares.");
            return;
        }
    }
    int cost = stock[i].price * count;
    if (buy == 1) {
        double oldCost = stock[i].avg * stock[i].owned; // 기존 매수 금액
        double totalCost = oldCost + cost;
        int totalCount = stock[i].owned + count;
        stock[i].avg = totalCost / totalCount; // 평균 매수가 계산
        stock[i].owned = totalCount;
        cash -= cost;
    } else {
        double profit = (stock[i].price - stock[i].avg) * count; // 매도 손익
        realized += profit;
        stock[i].owned -= count;
        cash += cost;
        if (stock[i].owned == 0) stock[i].avg = 0;
    }
    // 거래 내역 저장
    history[tradeCount].day = day;
    history[tradeCount].index = i;
    history[tradeCount].count = count;
    history[tradeCount].buy = buy;
    history[tradeCount].price = stock[i].price;
    tradeCount++;
    trades++;
    puts("Trade complete!");  
}

void show_market(void) { // 메인 화면
    color(14);
    printf("==========================================================================\n");
    puts("                     MARKET LAB | Trading Game");
    color(7);
    printf(" DAY %02d / 30 | Cash %d KRW | Target %d KRW\n", day, cash, TARGET);
    int total = assets();
    double returnRate = (total - START) * 100.0 / START;
    printf(" Assets %d KRW | Return %+.2f%% | Trades %d/3\n", total, returnRate, trades);
    printf(" Score %d/160 | Forecast cards left %d\n", score, 3 - cards);
    printf("==========================================================================\n");
    if (todayNews == -1) puts(" [NEWS] First trading day - market open");
    else {
        if (news[todayNews].good) color(12);
        else color(9);
        printf(" [NEWS] %s\n", news[todayNews].title);
        color(7);
    }
    printf("==========================================================================\n");
    for (int i = 0; i < STOCKS; i++) {
        if (stock[i].owned > 0) color(10);
        printf(" %d. %-18s ", i + 1, names[i]);
        if (stock[i].change > 0) color(12);
        else if (stock[i].change < 0) color(9);
        else color(7);
        printf("%8d KRW (%+5.1f%%)", stock[i].price, stock[i].change);
        if (stock[i].owned > 0) color(10);
        else color(7);
        printf(" | Held %d", stock[i].owned);
        if (stock[i].owned > 0) printf(" | Avg %.0f", stock[i].avg);
        color(7);
        putchar('\n');
    }
    printf("==========================================================================\n");
    if (day < 30) {
        int m = day / 10;
        printf(" Mission: Day %d | Assets %d KRW", (m + 1) * 10, goals[m]);
        if (m < 2) printf(" + Hold %d stock(s)", m + 1);
        putchar('\n');
        puts(" [1] Buy    [2] Sell     [3] Next day    [4] Chart");
        puts(" [5] History / Portfolio  [6] Forecast (10000 KRW)  [0] Exit");
    }
}

void portfolio(void) { // 보유 종목 및 거래 내역
    printf("Realized P/L %+.0f KRW\n", realized);
    for (int i = 0; i < STOCKS; i++) {
        if (stock[i].owned > 0) {
            double profit = (stock[i].price - stock[i].avg) * stock[i].owned;
            printf("%s | Held %d | P/L %+.0f KRW\n", names[i], stock[i].owned, profit);
        }
    }
    printf("Trade history (%d records, latest first)\n", tradeCount);
    // 최근 거래부터 출력
    for (int i = tradeCount - 1; i >= 0; i--) {
        printf("Day %02d | ", history[i].day);
        if (history[i].buy == 1) printf("Buy | ");
        else printf("Sell | ");
        int index = history[i].index;
        printf("%s | %d x %d KRW\n", names[index], history[i].count, history[i].price);
    }
}

void chart(void) { // 주가 그래프
    printf("Stock number (1-7) > ");
    int i = input() - 1;
    if (i < 0 || i >= STOCKS) return;
    printf("[%s] 20 blocks = starting price (max 40)\n", names[i]);
    for (int d = 1; d <= day; d++) {
        int price = stock[i].history[d];
        int width = price * 20 / prices[i]; // 시작 가격 기준 20칸
        if (width < 1) width = 1;
        if (width > 40) width = 40;
        printf("Day %02d | %8d KRW | ", d, price);
        if (d > 1 && price > stock[i].history[d - 1]) color(12);
        else if (d > 1 && price < stock[i].history[d - 1]) color(9);
        else color(7);
        for (int j = 0; j < width; j++) putchar('#');
        color(7);
        putchar('\n');
    }
}

void result(void) { // 최종 결과
    printf("==========================================================================\n");
    puts("FINAL RESULT");
    int total = assets();
    double returnRate = (total - START) * 100.0 / START;
    printf("Assets: %d KRW | Return: %+.2f%%\n", total, returnRate);
    for (int i = 0; i < 3; i++) {
        printf("Day %d mission: ", (i + 1) * 10);
        if (mission[i] == 1) puts("Passed");
        else puts("Failed");
    }
    printf("Score: %d/160 | Grade: ", score);
    if (score == 160) puts("S");
    else if (assets() >= TARGET) puts("A");
    else if (assets() >= START) puts("B");
    else puts("C");
    if (assets() >= TARGET) puts("Target reached!");
    else puts("Target missed.");
}

int main(void) {
    srand((unsigned int)time(NULL)); // 난수 초기화
    nextNews = rand() % NEWS_COUNT;
    for (int i = 0; i < STOCKS; i++) {
        stock[i].price = prices[i];
        stock[i].history[1] = prices[i];
    }
    while (day < DAYS) {
        system("cls");
        show_market();
        printf("Select > ");
        int menu = input();
        if (menu == 0 || feof(stdin)) break;
        switch (menu) {
        case 1: trade(1); break;
        case 2: trade(0); break;
        case 3: next_day(); break;
        case 4: chart(); break;
        case 5: portfolio(); break;
        case 6: forecast(); break;
        default: puts("Invalid menu number.");
        }
        if (day == DAYS) break;
        printf("Press Enter to continue...");
        int c = getchar(); // 엔터 입력 대기
        while (c != '\n' && c != EOF) {
            c = getchar();
        }
        if (c == EOF) break;
    }
    if (day == DAYS) {
        show_market();
        result();
    }
    puts("Goodbye.");
    return 0;
}
