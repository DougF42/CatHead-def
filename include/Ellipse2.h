/**
 * @file Ellipse2 - Define the Ellipse2 class
 *
 */
// Arduino only needed for the 'dump' routine
#include <Arduino.h>
#include <string>
#ifndef _E_L_L_I_P_S_E_2__H
#define _E_L_L_I_P_S_E_2__H

#define NO_CHANGE 32764

class Ellipse2 {
    private:
        float _a;  // semi_major axis length
        float _a2;  // semi-major squared
        float _b;  // Semi_minor axis length
        float _b2;  // semi-major squared
        float _b2_a2; //  b^2/a^2
        float _a2_b2; //  a^2/b^2
        float _h;  // location of center x
        float _k;  // location of origin in y
        std::string _myname;   // my name (for debug purposes)
        void do_precalculations();


    public:
        Ellipse2();
        Ellipse2(std::string myname);
        ~Ellipse2();
        void setup(float a, float b, float h, float k); 
        // NOMORE void setShape(float a, float b);  // actual dimensions
        void setShape(float a, float b);
        void set_Position(float posLR, float posUD);
        float get_semiMajor() { return(_a); }
        float get_semiMinor() { return(_b); }
        float get_h() {return(_h); }
        float get_k() {return(_k); }
        bool isInside(float x, float y);
        bool isOutside(float x, float y);
        void dumpElipse();
};
#endif
