#include <iostream>
#include <vector>
#include <future>
#include <thread>
#include <atomic>
#include <chrono>
#include <cmath>
#include <functional>
#include <string>
#include <exception>
#include <iomanip>
#include <clocale>

struct OperationCanceled : std::exception {
    const char* what() const noexcept override { return "Операция была отменена."; }
};

struct Result {
    std::string name;
    double value = 0.0;
};

enum class Status { Success, Canceled, Error };

struct Report {
    std::string name;
    Status status;
    double value = 0.0;
    std::string message;
};

std::future<Result> IntegrateAsync(
    std::function<double(double)> func,
    double a, double b, long long steps,
    std::atomic<bool>& cancel,
    std::string name)
{
    return std::async(std::launch::async,
        [func, a, b, steps, &cancel, name]() -> Result
        {
            const double h = (b - a) / steps;
            double sum = 0.0;

            for (long long i = 0; i < steps; ++i)
            {
                if (i % 10'000 == 0 && cancel.load(std::memory_order_relaxed))
                    throw OperationCanceled{};

                double x = a + i * h;
                sum += func(x);
            }

            return Result{ name, sum * h };
        });
}

Report AwaitAndReport(std::future<Result>& fut, const std::string& name)
{
    Report r;
    r.name = name;
    try
    {
        Result res = fut.get();
        r.status = Status::Success;
        r.value = res.value;
    }
    catch (const OperationCanceled& e)
    {
        r.status = Status::Canceled;
        r.message = e.what();
    }
    catch (const std::exception& e)
    {
        r.status = Status::Error;
        r.message = e.what();
    }
    return r;
}

void PrintReport(const Report& r)
{
    std::cout << "Функция: " << r.name << "\n";
    switch (r.status)
    {
    case Status::Success:
        std::cout << "Статус: Успех\n";
        std::cout << "Интеграл: "
            << std::fixed << std::setprecision(6) << r.value << "\n";
        break;
    case Status::Canceled:
        std::cout << "Статус: Отменено\n";
        std::cout << "Сообщение: " << r.message << "\n";
        break;
    case Status::Error:
        std::cout << "Статус: Ошибка\n";
        std::cout << "Сообщение: " << r.message << "\n";
        break;
    }
    std::cout << "\n";
}

int main()
{
    setlocale(LC_ALL, "Russian");

    std::atomic<bool> cancel{ false };

    std::thread timer([&cancel]()
        {
            std::this_thread::sleep_for(std::chrono::seconds(8));
            cancel.store(true);
        });
    timer.detach();

    const double a = 0.0, b = 2.0;
    const long long steps = 10'000'000;

    auto f1 = IntegrateAsync([](double x) { return x * x; }, a, b, steps, cancel, "x^2");
    auto f2 = IntegrateAsync([](double x) { return std::sin(x); }, a, b, steps, cancel, "sin(x)");
    auto f3 = IntegrateAsync([](double x) { return std::exp(-x * x); }, a, b, steps, cancel, "e^(-x^2)");

    std::vector<Report> reports;
    reports.push_back(AwaitAndReport(f1, "x^2"));
    reports.push_back(AwaitAndReport(f2, "sin(x)"));
    reports.push_back(AwaitAndReport(f3, "e^(-x^2)"));

    for (const auto& rep : reports)
        PrintReport(rep);

    std::cout << "Работа завершена. Нажмите Enter...\n";
    std::cin.get();
    return 0;
}