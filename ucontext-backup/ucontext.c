#include<stdio.h>
#include<ucontext.h>

/*
    ./ucontext
    count is 1
    count is 2
    count is 3
    count is 4
    count is 1
    count is 5
*/
ucontext_t maintext;
ucontext_t ut[3];

int count = 0;

void func1(void){
    while(count++<20){
        printf("count is 1\n");
        swapcontext(&ut[0],&maintext);
        printf("count is 4\n");
    }
}

void func2(void){
    while(count++<20){
        printf("count is 2\n");
        swapcontext(&ut[1],&maintext);
        printf("count is 5\n");
    }
}

void func3(void){
    while(count++<20){
        printf("count is 3\n");
        swapcontext(&ut[2],&maintext);
        printf("count is 6\n");
    }
}
int main(){
    char stack1[2048] = {0};
    char stack2[2048] = {0};
    char stack3[2048] = {0};

    getcontext(&ut[0]);
    ut[0].uc_stack.ss_sp = stack1;
    ut[0].uc_stack.ss_size = sizeof(stack1);
    ut[0].uc_link = &maintext;
    makecontext(&ut[0],func1,0);

    getcontext(&ut[1]);
    ut[1].uc_stack.ss_sp = stack2;
    ut[1].uc_stack.ss_size = sizeof(stack2);
    ut[1].uc_link = &maintext;
    makecontext(&ut[1],func2,0);

    getcontext(&ut[2]);
    ut[2].uc_stack.ss_sp = stack2;
    ut[2].uc_stack.ss_size = sizeof(stack3);
    ut[2].uc_link = &maintext;
    makecontext(&ut[2],func3,0);

    printf("swapcontext\n");
    while(count<20){
        swapcontext(&maintext,&ut[count%3]);
    }
    printf("swapcontext finshed\n");

    return 0;
}