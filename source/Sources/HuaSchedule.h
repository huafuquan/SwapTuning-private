// Pure scheduler policy shared by daemon and host counter tests.
static int hua_controlDue(double now,double deadline,int initial,int changed){return initial||changed||now>=deadline;}
static int hua_sampleDue(int requested,int applied){(void)applied;return requested;}
