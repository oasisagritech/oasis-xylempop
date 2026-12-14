#include <Arduino.h>
#include "hardware/adc.h"
#include "hardware/regs/adc.h"
#include "hardware/structs/adc.h"
#include "hardware/clocks.h"

static uint16_t samples[62500];
void setup() {
  Serial1.setTX(0); Serial1.setRX(1); Serial1.begin(115200);
  adc_init(); adc_gpio_init(26); adc_select_input(0);
  adc_set_clkdiv(clock_get_hz(clk_adc)/500000.0f-1.0f);
  adc_fifo_setup(true,false,1,false,false);
}
void loop() {
  if (!Serial1.available() || Serial1.read()!='B') return;
  adc_run(false); adc_fifo_drain();
  adc_hw->fcs |= ADC_FCS_OVER_BITS;
  adc_run(true);
  for (size_t i=0;i<62500;++i) samples[i]=adc_fifo_get_blocking();
  adc_run(false);
  bool lost=adc_hw->fcs & ADC_FCS_OVER_BITS;
  uint32_t sum=0;
  for (uint16_t v:samples) sum+=v;
  int center=sum/62500,peak=0,rails=0,events=0,quiet=500;
  for (uint16_t v:samples) {
    int amplitude=abs((int)v-center);
    peak=max(peak,amplitude);
    if (v<=4 || v>=4091) ++rails;
    if (amplitude>=80) {
      if (quiet>=500) ++events;
      quiet=0;
    } else if (quiet<500) ++quiet;
  }
  Serial1.printf("%d,%d,%d,%d\n",lost?0:62500,events,peak,rails);
}
