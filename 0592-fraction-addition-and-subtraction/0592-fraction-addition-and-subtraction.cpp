/*
 * Approach: Parse fractions one at a time with a stringstream ("+1/3" reads
 * as numerator +1, '/', denominator 3). Accumulate num/den by cross-
 * multiplying and reduce by the gcd after every step to keep numbers small.
 * The denominator stays positive, so the sign lives in the numerator.
 *
 * Time:  O(n) for n characters (gcd on tiny values is effectively constant)
 * Space: O(1) besides the output
 */
class Solution {
public:
    string fractionAddition(string expression) {
        istringstream in(expression);
        long long num = 0, den = 1, a, b;
        char slash;
        while (in >> a >> slash >> b) {
            num = num * b + a * den;
            den *= b;
            long long g = gcd(llabs(num), den);
            num /= g;
            den /= g;
        }
        return to_string(num) + "/" + to_string(den);
    }
};
