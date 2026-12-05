// آلة حاسبة نصية باستخدام المحلل التنازلي التعاودي (Recursive Descent)
//
// القواعد (من الأقل أولوية إلى الأعلى):
//   expression := term   (('+' | '-') term)*
//   term       := unary  (('*' | '/') unary)*
//   unary      := ('+' | '-') unary | power
//   power      := factor ('^' unary)?        // من اليمين إلى اليسار: 2^3^2 = 2^9
//   factor     := number | constant | function '(' expression ')' | '(' expression ')'
//
// الدوال: sqrt cbrt log ln log2 exp abs floor ceil round
//         sin cos tan (بالدرجات) asin acos atan (الناتج بالدرجات)
// الثوابت: pi و e

#include <iostream>
#include <string>
#include <cmath>
#include <cctype>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const double PI = acos(-1.0);

double toRadians(double degrees) { return degrees * PI / 180.0; }
double toDegrees(double radians) { return radians * 180.0 / PI; }

// يحذف بقايا التقريب الصغيرة جدًا، فيصبح sin(180) صفرًا بدل 1.2e-16
double cleanTiny(double value) { return fabs(value) < 1e-12 ? 0.0 : value; }

class Parser
{
public:
    explicit Parser(const string& text) : line(text), position(0) {}

    double parse()
    {
        double result = expression();

        skipSpaces();
        if (position < line.length())
        {
            error("رمز غير متوقع " + describe(position));
        }

        return result;
    }

private:
    const string& line;
    size_t position;

    // يصف الحرف الحالي؛ الحروف غير الإنجليزية (مثل العربية) تُكتب بعدة بايتات في UTF-8
    string describe(size_t at) const
    {
        unsigned char current = static_cast<unsigned char>(line[at]);
        if (current >= 128)
        {
            return "حرف غير مدعوم";
        }
        return "'" + string(1, line[at]) + "'";
    }

    [[noreturn]] void error(const string& message) const
    {
        throw runtime_error(message + " عند الموضع " + to_string(position + 1));
    }

    void skipSpaces()
    {
        while (position < line.length() && isspace(static_cast<unsigned char>(line[position])))
        {
            position++;
        }
    }

    // ينظر إلى الحرف التالي دون استهلاكه، ويعيد '\0' عند نهاية السطر
    char peek()
    {
        skipSpaces();
        return position < line.length() ? line[position] : '\0';
    }

    double number()
    {
        skipSpaces();

        size_t start = position;
        bool hasDigits = false;
        bool hasDecimalPoint = false;

        while (position < line.length())
        {
            char current = line[position];

            if (isdigit(static_cast<unsigned char>(current)))
            {
                hasDigits = true;
                position++;
            }
            else if (current == '.' && !hasDecimalPoint)
            {
                hasDecimalPoint = true;
                position++;
            }
            else
            {
                break;
            }
        }

        if (!hasDigits)
        {
            position = start;
            if (position >= line.length())
            {
                error("المسألة ناقصة، كان متوقعًا رقم");
            }
            error("كان متوقعًا رقم بدل " + describe(position));
        }

        // stod أدق من بناء الرقم يدويًا بالضرب في 0.1
        return stod(line.substr(start, position - start));
    }

    double factor()
    {
        if (peek() == '(')
        {
            size_t openPosition = position;
            position++;

            double result = expression();

            if (peek() != ')')
            {
                position = openPosition;
                error("القوس '(' غير مغلق");
            }
            position++;

            return result;
        }

        if (isalpha(static_cast<unsigned char>(peek())))
        {
            return identifier();
        }

        return number();
    }

    string readName()
    {
        size_t start = position;
        while (position < line.length() && isalnum(static_cast<unsigned char>(line[position])))
        {
            position++;
        }
        return line.substr(start, position - start);
    }

    double identifier()
    {
        size_t nameStart = position;
        string name = readName();

        if (name == "pi")
        {
            return PI;
        }
        if (name == "e")
        {
            return exp(1.0);
        }

        if (peek() != '(')
        {
            position = nameStart;
            if (isFunction(name))
            {
                error("الدالة " + name + " تحتاج إلى قوسين، مثل " + name + "(9)");
            }
            error("اسم غير معروف '" + name + "'");
        }

        if (!isFunction(name))
        {
            position = nameStart;
            error("دالة غير معروفة '" + name + "'");
        }

        size_t openPosition = position;
        position++;

        double argument = expression();

        if (peek() != ')')
        {
            position = openPosition;
            error("القوس '(' غير مغلق");
        }
        position++;

        return callFunction(name, argument, nameStart);
    }

    static bool isFunction(const string& name)
    {
        static const char* names[] = {
            "sqrt", "cbrt", "log", "ln", "log2", "exp", "abs", "floor", "ceil", "round",
            "sin", "cos", "tan", "asin", "acos", "atan"
        };
        for (const char* known : names)
        {
            if (name == known)
            {
                return true;
            }
        }
        return false;
    }

    double callFunction(const string& name, double x, size_t nameStart)
    {
        // نعيد الموضع إلى بداية اسم الدالة حتى تشير رسالة الخطأ إليها
        auto fail = [&](const string& message)
        {
            position = nameStart;
            error(message);
        };

        if (name == "sqrt")
        {
            if (x < 0) fail("لا يوجد جذر تربيعي لعدد سالب");
            return sqrt(x);
        }
        if (name == "cbrt") return cbrt(x);
        if (name == "log")
        {
            if (x <= 0) fail("اللوغاريتم معرّف للأعداد الموجبة فقط");
            return log10(x);
        }
        if (name == "ln")
        {
            if (x <= 0) fail("اللوغاريتم الطبيعي معرّف للأعداد الموجبة فقط");
            return log(x);
        }
        if (name == "log2")
        {
            if (x <= 0) fail("اللوغاريتم معرّف للأعداد الموجبة فقط");
            return log2(x);
        }
        if (name == "exp") return exp(x);
        if (name == "abs") return fabs(x);
        if (name == "floor") return floor(x);
        if (name == "ceil") return ceil(x);
        if (name == "round") return round(x);

        if (name == "sin") return cleanTiny(sin(toRadians(x)));
        if (name == "cos") return cleanTiny(cos(toRadians(x)));
        if (name == "tan")
        {
            // tan غير معرّف عند 90 و 270 و ... درجة
            if (fabs(fmod(fabs(x), 180.0) - 90.0) < 1e-9) fail("tan غير معرّف عند هذه الزاوية");
            return cleanTiny(tan(toRadians(x)));
        }
        if (name == "asin" || name == "acos")
        {
            if (x < -1 || x > 1) fail(name + " معرّف للقيم بين -1 و 1 فقط");
            return toDegrees(name == "asin" ? asin(x) : acos(x));
        }
        if (name == "atan") return toDegrees(atan(x));

        fail("دالة غير معروفة '" + name + "'");
        return 0; // لا يُنفَّذ
    }

    double power()
    {
        double base = factor();

        if (peek() == '^')
        {
            position++;

            // unary هنا يسمح بـ 2^-1 ويحافظ على الترابط من اليمين
            double exponent = unary();
            double result = pow(base, exponent);

            if (isnan(result))
            {
                error("عملية أس غير معرّفة رياضيًا");
            }

            return result;
        }

        return base;
    }

    // السالب أقل أولوية من الأس، لذلك -2^2 = -(2^2) = -4
    double unary()
    {
        char current = peek();

        if (current == '-')
        {
            position++;
            return -unary();
        }

        if (current == '+')
        {
            position++;
            return unary();
        }

        return power();
    }

    double term()
    {
        double result = unary();

        while (true)
        {
            char op = peek();

            if (op == '*')
            {
                position++;
                result *= unary();
            }
            else if (op == '/')
            {
                size_t operatorPosition = position;
                position++;

                double divisor = unary();
                if (divisor == 0.0)
                {
                    position = operatorPosition;
                    error("لا يمكن القسمة على صفر");
                }

                result /= divisor;
            }
            else
            {
                break;
            }
        }

        return result;
    }

    double expression()
    {
        double result = term();

        while (true)
        {
            char op = peek();

            if (op == '+')
            {
                position++;
                result += term();
            }
            else if (op == '-')
            {
                position++;
                result -= term();
            }
            else
            {
                break;
            }
        }

        return result;
    }
};

bool isBlank(const string& text)
{
    for (char current : text)
    {
        if (!isspace(static_cast<unsigned char>(current)))
        {
            return false;
        }
    }
    return true;
}

int main()
{
#ifdef _WIN32
    // لعرض النص العربي بشكل صحيح في طرفية ويندوز
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    cout << "آلة حاسبة: + - * / ^ والأقواس" << endl;
    cout << "الدوال: sqrt cbrt log ln log2 exp abs floor ceil round" << endl;
    cout << "        sin cos tan asin acos atan (الزوايا بالدرجات)" << endl;
    cout << "الثوابت: pi e" << endl;
    cout << "اكتب 'خروج' أو 'exit' أو اترك السطر فارغًا للإنهاء" << endl;

    string line;

    while (true)
    {
        cout << endl << "ادخل المسألة: ";

        if (!getline(cin, line))
        {
            break; // نهاية الإدخال
        }

        if (isBlank(line) || line == "exit" || line == "خروج")
        {
            break;
        }

        try
        {
            Parser parser(line);
            double result = parser.parse();

            if (isinf(result))
            {
                cout << "خطأ: الناتج أكبر من أن يُمثَّل" << endl;
                continue;
            }

            if (result == 0.0)
            {
                result = 0.0; // تجنّب طباعة -0
            }

            cout.precision(12);
            cout << "الناتج = " << result << endl;
        }
        catch (const exception& ex)
        {
            cout << "خطأ: " << ex.what() << endl;
        }
    }

    cout << "مع السلامة" << endl;
    return 0;
}
