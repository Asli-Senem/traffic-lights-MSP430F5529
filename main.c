#include <msp430.h>
#include <stdbool.h>

//setup                                        //Looks cooler
#define AUTO_ROT_SETUP        P2DIR |= BIT0    //P2.0
#define AUTO_GELB_SETUP       P2DIR |= BIT4    //P2.4
#define AUTO_GRUN_SETUP       P2DIR |= BIT2    //P2.2
#define FUSSGANGER_ROT_SETUP  P1DIR |= BIT2    //P1.2
#define FUSSGANGER_GRUN_SETUP P1DIR |= BIT3    //P1.3
#define BUTTON_SETUP          P1DIR &= ~BIT1   //P1.1

// in order to not forget which pin they go
#define AUTO_ROT        BIT0    //P2.0
#define AUTO_GELB       BIT4    //P2.4
#define AUTO_GRUN       BIT2    //P2.2
#define FUSSGANGER_ROT  BIT2    //P1.2
#define FUSSGANGER_GRUN BIT3    //P1.3
#define BUTTON          BIT1    //P1.1


void streetCross(void){         //function for crossing the street

    volatile unsigned int i;    //for countdown
    volatile unsigned int j;
    unsigned int next_toggle = 40950;   //for warning the pedestrians, you'll see
    int state = 0;              //for lock mechanism
    TA0CCR0 = 65535;
    TA0CTL = TASSEL_1 + ID_3 + MC_1 + TACLR;    //estimately 16 seconds

    bool has_pedestrians_passed = false;
    while(!has_pedestrians_passed){
    unsigned int timer = TA0R;                  //so every 4095 tick equals to 1 second

    if ((timer <= 8190) && (state == 0)){       //2 seconds
        P2OUT &= ~AUTO_GRUN             //turn P2.2 low (green light)
        P2OUT |= AUTO_GELB              //turn P2.4 high (yellow light)
        state = 1;
    }
    if ((8190<timer) && (timer <= 16380) && (state == 1)){   //2-4 seconds
        P2OUT &= ~AUTO_GELB             //turn P2.4 low
        P2OUT |= AUTO_ROT               //turn P2.4 high (red light)
        state = 2;
    }
    if ((20475 < timer) && (timer <= 40950) && (state == 2)){  //5-10 seconds, let the pedestrians pass
        P1OUT &= ~FUSSGANGER_ROT;             //turn pedestrian red low
        P1OUT |= FUSSGANGER_GRUN;             //turn pedestrian green high
        state = 3;
    }
    if ((40950 < timer) && (timer <=61425) && (state == 3)){    //10-15 seconds

            if (timer >= next_toggle) {
                P1OUT ^= FUSSGANGER_GRUN;
                P1OUT ^= FUSSGANGER_ROT;

                // toggle timer limit up
                next_toggle += 2048;
            }

    }
    if(TA0CTL & TAIFG){
        P1OUT &= ~FUSSGANGER_GRUN           //turn pedestrian green low
        P1OUT |= FUSSGANGER_ROT             //turn pedestrian red high
        TA0CTL &= ~TAIFG;                   //reset the Timer flag
        TA0CTL &= ~MC_1;                    //stop timer
        has_pedestrians_passed = true;      //break the loop
    }

    }
}
void main(void)
{
    WDTCTL = WDTPW | WDTHOLD;

    // SETUP
    AUTO_ROT_SETUP;
    AUTO_GELB_SETUP;
    AUTO_GRUN_SETUP;
    FUSSGANGER_ROT_SETUP;
    FUSSGANGER_GRUN_SETUP;
    BUTTON_SETUP;               //calling the marcos to get them work
    P1REN |= BUTTON;            //P1.1 resistor enabled, pull up
    P1OUT |= BUTTON;
    P2OUT &= ~(AUTO_ROT | AUTO_GELB | AUTO_GRUN);   //making sure the lights all are turned off
    P1OUT &= ~(FUSSGANGER_ROT | FUSSGANGER_GRUN);

    //is car lights green?
    bool auto_is_green = false; // for the lock mechanism

    while(1)
    {
        bool is_pressed = (P1IN & BUTTON);     //turns true if NOT pressed
        switch(is_pressed){
            case true:                          //if not pressed, the light stays green for cars and red for pedestrians
                if(auto_is_green == false){     //will run if the auto_is_green turns false
                    P2OUT &= ~AUTO_ROT;
                    P1OUT &= ~FUSSGANGER_GRUN;      //just to be sure these stay low
                    P2OUT |= AUTO_GRUN;
                    P1OUT |= FUSSGANGER_ROT;        //do not pass dear pedestrians
                    auto_is_green = true;           //we are now sure the cars are running.
                }
                break;
            case false:                         //calls streetCross function when the button is pressed
                __delay_cycles(150000); // Debounce for 150 ms

                // Is button still pressed?
                if ((P1IN & BUTTON) == 0) {
                    streetCross();
                    auto_is_green = false; //streetCross function does not turns red light to green.
                }
                break;
            default:                            //making sure no one dies
                P2OUT &= ~AUTO_ROT;
                P1OUT &= ~FUSSGANGER_GRUN;
                P2OUT |= AUTO_GRUN;
                P1OUT |= FUSSGANGER_ROT;
                break;
        }
    }

}
