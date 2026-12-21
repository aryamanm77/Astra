#include <stdbool.h>
#include <stdio.h>
#include <string.h>
typedef struct {
    const char *question;
    bool answer;
    const char *explanation;
} Question;
static const Question questions[] = {
#include "../src/quiz_bank.inc"
};
int main(void) {
    int yes = 0, no = 0;
    size_t n = sizeof questions / sizeof questions[0];
    if (n < 50)
        return 1;
    for (size_t i = 0; i < n; i++) {
        if (!questions[i].question || strlen(questions[i].question) <= 5)
            return 2;
        if (!questions[i].explanation || strlen(questions[i].explanation) <= 5)
            return 3;
        if (questions[i].answer)
            yes++;
        else
            no++;
        for (size_t j = 0; j < i; j++)
            if (!strcmp(questions[i].question, questions[j].question))
                return 4;
    }
    if (!yes || !no)
        return 5;
    printf("PASS %zu local viva questions, distinct and with answers and explanations\n", n);
    return 0;
}
