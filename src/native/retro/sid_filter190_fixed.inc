/* Ring-3 integer approximation: avoid x87 state requirements in cooperative
 * application execution. Two cascaded one-pole stages with bounded feedback.
 * Model-dependent cutoff/feedback, not calibrated MOS silicon. */
static unsigned sid_model189=8580,sid_alpha190,sid_res190;
static int sid_lo190,sid_bp190;
static void sid_filter_reset187(void){sid_lo190=sid_bp190=0;}
static void sid_filter_coeff187(unsigned cutoff,unsigned resonance){unsigned t=cutoff&2047u;unsigned hz=sid_model189==6581?180u+((t*t/2047u)*9000u)/2047u:30u+t*9470u/2047u;sid_alpha190=hz*256u/(3500u+hz);sid_res190=(resonance&15u)*(sid_model189==6581?5u:6u);}
static int16_t sid_filter_mix187(int direct,int filtered,unsigned mode){int in=filtered-sid_bp190*(int)sid_res190/128;sid_lo190+=(in-sid_lo190)*(int)sid_alpha190/256;int hp=in-sid_lo190;sid_bp190+=(hp-sid_bp190)*(int)sid_alpha190/256;int v=(direct+((mode&16)?sid_lo190:0)+((mode&32)?sid_bp190:0)+((mode&64)?hp:0))*(int)(mode&15)/4;return (int16_t)(v>32767?32767:v< -32768?-32768:v);}
