import std;
import Smoke.App;

int main()
{
    const std::string expected = "2 words";
    const std::string described = describe("two words");

    std::println("{}", described);

    if (described != expected)
    {
        return 1;
    }

    return 0;
}
