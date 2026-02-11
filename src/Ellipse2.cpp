/**
 * @file Ellipse2 - Define the Ellipse2 class
 * 
 * The ellipse is defined by its semi-major and semi-minor axis.
 * These parameters both must be greater than 0, and (a >=b)
 * (I.E.: Major axis parallel to x axis)
 * 
 * The h and k define the center of the ellipse.
 * 
 * The getx and gety functiond only return values from quadrent 1 
 * of the ellipse, The x and y positions offset by h and k.
 * 
 * Standard equation (major axis parallel to x axis)
 *      (x-h)^2/a^2 - (y-k)^2/b^2 = 1
 * However, simplify by assuming the elipse is ceneter at 0,0,
 * and applyl offsets before/after the calc.
 * 
 * Solve for y given X0, a,b, h, k
 *      (x0-h)^2/a^2 - (y-k)^2/b^2 -1 = 1
 * 
 * Simplify - origin at 0,0 x=x0-h,  y=y0-k
 *      x = x0 - h;
 *      x^2/a^2 + y^2/b^2 = 1
 * 
 *      x^2/a^2 = 1 - y^2/b^2
 * 
 *      x^2/a^2-1 = -y^2/b^2
 *      1- x^2/a^2 = y^2/b^2
 *      b^2*(1-x^2/a^2) = y^2
 *      b^2 - b^2*(x^2/a^2) = y^2
 *      b2  - x2 * b2_a2    =y2
 */

#include "Ellipse2.h"
#include <math.h>

Ellipse2::Ellipse2()
{
    Ellipse2(std::string("NONAME"));
}

Ellipse2::Ellipse2(std::string name)
{
    _a = 0;
    _b = 0;
    _h = 0;
    _k = 0;
    _a2 = 0;
    _b2 = 0;
    _b2_a2 = 0;
    _myname = name;
}


Ellipse2::~Ellipse2()
{
    return;
}


/**
 * Set up the ellipse.
 *   In addition to initialization, this pre-calculates the parts
 * of the eclipse equation that are constant for a given major/minor
 * axis.
 *
 *  * The ellipse is defined by its semi-major and semi-minor axis.
 * These parameters both must be greater than 0, and (a >=b)
 * The h and k define the center of the ellipse.
 *
 * @param a The x or horiz direction) is the semi-major axis length.
 * @param b The y or vert direction) is the semi-minor axis length.
 * @param h The dist (x or horiz) from elipse 0 to center of display.
 * @param k The dist (y or vert) from elipse 0 to center of display.
 */
void Ellipse2::setup(float a, float b, float h, float k)
{
    _a = a;
    _b = b;
    set_Position(h, k);
    do_precalculations();
}

/**
 * @brief Do precalculations after setting one or more parameters
 *    The primary parameters are the _a, _b_, _h and _k. Once
 *  these are known, there are a number of calculations that will
 *  not change while actually generating the ellipse - these are 
 *  done once, here, to save time.
 */
void Ellipse2::do_precalculations()
{
    _a2 = _a * _a;
    _b2 = _b * _b;
    _b2_a2 = _b2 / _a2;
    _a2_b2 = _a2 / _b2;
    return;
}

/**
 * @brief Set the Shape (H and K) of the elipse
 * 
 *   This sets the actual dimension of the elipse.
 * Note that using 'NO_CHANGE' keeps the original
 * value.
 * 
 *   The value NO_CHANGE will keep the original setting
 * for either the Semi-major OR semi-minor axis.
 * 
 * @param a  Length of the Semi-major axis (FLOAT!)
 * @param b  Length of the Semi-minor axis (FLOAT!)
 * 
 */
void Ellipse2::setShape(float a, float b)
{
    if (a != NO_CHANGE)  _a = a;
    if (b != NO_CHANGE)  _b = b;
    do_precalculations();
    return;
}

/**
 * @brief Set the center Position of the ellipse
 * 
 * @param posLR The horizontal position of 
 *               the ellipse (left to right).
 *               Signed, 0 is center.
 * 
 * @param posUD The vertical position of
 *               the ellipse (up to down).
 *               Signed, 0 is center.
 */
void Ellipse2::set_Position(float posLR, float posUD)
{
    Serial.printf("--Args are (%f, %f)\r\n", posLR, posUD);
    if (posLR != NO_CHANGE) _h = posLR;
    if (posUD != NO_CHANGE) _k = posUD;
    // Serial.printf("--New h,k for %s are (%f,%f)\r\n", _myname.c_str(), _h, _k);
    return;
}


/**
 * @brief is the given point inside, the ellipse?
 * 
 * @param x - the X coordinate of the point to check
 * @param y - the y coordinate of the point to check
 * @return true - the point (x,y) is inside the ellipse
 */
bool Ellipse2::isInside(float x, float y)
{

    // checking the equation of
    // ellipse with the given point
    float xh2 = (x - _h) * (x - _h);  //(x-h)^2
    float yk2 = (y - _k) * (y - _k);  //(y-k)^2
    float p = xh2 / _a2 + yk2 / _b2;
    if (p < 1.0)
        return (true); // inside
    return (false);
}

/**
 * @brief is the given point outside (or ON) the ellipse?
 * 
 * @param x - the X coordinate of the point to check
 * @param y - the y coordinate of the point to chec
 * @return: true  - point (x,y) is on or inside the ellipse
 */
bool Ellipse2::isOutside(float x, float y) 
{

    // ellipse with the given point
    float xh2 = (x - _h) * (x - _h);
    float yk2 = (y - _k) * (y - _k);
    float p = xh2 / _a2 + yk2 / _b2;
    if (p >= 1.0)
        return (true); // Outside
    return (false);
}

/**
 * Dump the eliipse parameters to the screen
 *        float _a;  // semi_major axis length
        float _a2;  // semi-major squared
        float _b;  // Semi_minor axis length
        float _b2;  // semi-major squared
        float _b2_a2; //  b^2/a^2
        float _a2_b2; //  a^2/b^2
        float _h;  // location of center x
        float _k;  // location of origin in y
 */
void Ellipse2::dumpElipse()
{
    Serial.print("Semi-major/minor axis:"); 
    Serial.print(_a); Serial.print(", "); Serial.println(_b);

    Serial.print(" Center at ");
    Serial.print(_h); Serial.print(", "); Serial.println(_k);

}