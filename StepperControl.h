#ifndef STEPPERCONTROL__H
#define STEPPERCONTROL__H

class Controller { 
  public:
    MOTORCONTROL();
    ~MOTORCONTROL();
    void initStepper();
    void ForWard();
    void upWard();
    void stopMotor();
    void manualForwardStep();
    void manualReverseStep();

  private:

};

#endif