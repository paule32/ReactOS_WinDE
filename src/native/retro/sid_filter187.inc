/* Topology-preserving state-variable approximation of the SID analog
 * multimode filter. Linear 8580-like cutoff law, not calibrated silicon.
 * At 22.05 kHz cap the cutoff below Nyquist. No external analog input. */
static unsigned sid_model189=8580;
static double sid_ic1, sid_ic2, sid_a1, sid_a2, sid_a3, sid_k;
static void sid_filter_reset187(void)
{
    sid_ic1 = sid_ic2 = 0.0;
}
static void sid_filter_coeff187(unsigned cutoff, unsigned resonance)
{
    double t=(double)(cutoff&2047u)/2047.0;
    /* 6581: curved cutoff and a knee; 8580: near-linear. Approximate, not measured. */
    double hz=sid_model189==6581?180.0+9000.0*t*t:30.0+9470.0*t;
    double x = 3.141592653589793 * hz / 22050.0, x2 = x*x;
    /* tan(pi*f/fs) evaluated once per block using bounded Taylor ratios. */
    double sn = x*(1.0-x2/6.0+x2*x2/120.0-x2*x2*x2/5040.0);
    double cs = 1.0-x2/2.0+x2*x2/24.0-x2*x2*x2/720.0+x2*x2*x2*x2/40320.0;
    double g = sn/cs;
    sid_k = sid_model189==6581?2.0-1.6*(double)(resonance&15u)/15.0:
        1.8 - 1.55 * (double)(resonance & 15u) / 15.0;
    sid_a1 = 1.0/(1.0+g*(g+sid_k));
    sid_a2 = g*sid_a1;
    sid_a3 = g*sid_a2;
}
static double sid_filter_sample187(double in, unsigned mode)
{
    double v3 = in-sid_ic2;
    double bp = sid_a1*sid_ic1+sid_a2*v3;
    double lp = sid_ic2+sid_a2*sid_ic1+sid_a3*v3;
    sid_ic1 = 2.0*bp-sid_ic1;
    sid_ic2 = 2.0*lp-sid_ic2;
    double hp = in-sid_k*bp-lp;
    return ((mode&16u)?lp:0.0)+((mode&32u)?bp:0.0)+((mode&64u)?hp:0.0);
}
static int16_t sid_filter_mix187(int direct, int filtered, unsigned mode)
{
    double output = (direct+sid_filter_sample187(filtered,mode))*(double)(mode&15u)/4.0;
    if(output>32767.0) return 32767;
    if(output< -32768.0) return -32768;
    return (int16_t)output;
}
