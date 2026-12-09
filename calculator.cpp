#include <iostream>
#include <memory>
#include <unordered_map>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace Calculator {

    namespace Core {

        enum class OperationType : int {
            Addition = 1,
            Subtraction = 2,
            Multiplication = 3,
            Division = 4,
            Exit = 5
        };

        class ArithmeticException : public std::runtime_error {
        public:
            using std::runtime_error::runtime_error;
        };

        class DivisionByZeroException final
            : public ArithmeticException {
        public:
            DivisionByZeroException()
                : ArithmeticException("Error: Division by zero!") {}
        };

        template <typename T>
        struct Operands {
            static_assert(
                std::is_arithmetic_v<T>,
                "Operands must be arithmetic types"
            );

            T first{};
            T second{};
        };

        template <typename T>
        class IOperation {
        public:
            virtual ~IOperation() = default;

            [[nodiscard]]
            virtual T execute(const Operands<T>& operands) const = 0;
        };

    }

    namespace Operations {

        template <typename T>
        class Addition final : public Core::IOperation<T> {
        public:
            T execute(const Core::Operands<T>& operands) const override {
                return operands.first + operands.second;
            }
        };

        template <typename T>
        class Subtraction final : public Core::IOperation<T> {
        public:
            T execute(const Core::Operands<T>& operands) const override {
                return operands.first - operands.second;
            }
        };

        template <typename T>
        class Multiplication final : public Core::IOperation<T> {
        public:
            T execute(const Core::Operands<T>& operands) const override {
                return operands.first * operands.second;
            }
        };

        template <typename T>
        class Division final : public Core::IOperation<T> {
        public:
            T execute(const Core::Operands<T>& operands) const override {
                if (operands.second == T{}) {
                    throw Core::DivisionByZeroException();
                }

                return operands.first / operands.second;
            }
        };

    }

    namespace Infrastructure {

        template <typename T>
        class OperationRegistry {
        private:
            using OperationPtr =
                std::unique_ptr<Core::IOperation<T>>;

            std::unordered_map<int, OperationPtr> operations;

        public:
            template <typename Operation>
            void registerOperation(Core::OperationType type) {
                static_assert(
                    std::is_base_of_v<Core::IOperation<T>, Operation>,
                    "Operation must implement IOperation"
                );

                operations.insert_or_assign(
                    static_cast<int>(type),
                    std::make_unique<Operation>()
                );
            }

            [[nodiscard]]
            bool contains(int choice) const {
                return operations.find(choice) != operations.end();
            }

            [[nodiscard]]
            const Core::IOperation<T>& resolve(int choice) const {
                return *operations.at(choice);
            }
        };

        template <typename T>
        class OperationFactory {
        public:
            [[nodiscard]]
            static OperationRegistry<T> createDefaultRegistry() {
                OperationRegistry<T> registry;

                registry.template registerOperation<
                    Operations::Addition<T>
                >(Core::OperationType::Addition);

                registry.template registerOperation<
                    Operations::Subtraction<T>
                >(Core::OperationType::Subtraction);

                registry.template registerOperation<
                    Operations::Multiplication<T>
                >(Core::OperationType::Multiplication);

                registry.template registerOperation<
                    Operations::Division<T>
                >(Core::OperationType::Division);

                return registry;
            }
        };

    }

    namespace Presentation {

        class ConsoleInterface {
        private:
            std::istream& input;
            std::ostream& output;

        public:
            ConsoleInterface(
                std::istream& inputStream,
                std::ostream& outputStream
            ) : input(inputStream), output(outputStream) {}

            void showMenu() const {
                output << "\n=== SIMPLE CALCULATOR ===" << std::endl;
                output << "1. Addition (+)" << std::endl;
                output << "2. Subtraction (-)" << std::endl;
                output << "3. Multiplication (*)" << std::endl;
                output << "4. Division (/)" << std::endl;
                output << "5. Exit" << std::endl;
            }

            bool readChoice(int& choice) const {
                output << "Choose an option (1-5): ";
                return static_cast<bool>(input >> choice);
            }

            template <typename T>
            bool readOperands(Core::Operands<T>& operands) const {
                output << "Enter first number: ";

                if (!(input >> operands.first)) {
                    return false;
                }

                output << "Enter second number: ";

                return static_cast<bool>(input >> operands.second);
            }

            template <typename T>
            void displayResult(const T& result) const {
                output << "Result: " << result << std::endl;
            }

            void displayError(const std::exception& error) const {
                output << error.what() << std::endl;
            }

            void displayInvalidChoice() const {
                output << "Invalid choice! Please try again."
                       << std::endl;
            }

            void displayExitMessage() const {
                output << "Exiting program. Goodbye!" << std::endl;
            }
        };

    }

    namespace Application {

        template <typename T>
        class CalculationService {
        private:
            Infrastructure::OperationRegistry<T> registry;

        public:
            explicit CalculationService(
                Infrastructure::OperationRegistry<T> operationRegistry
            ) : registry(std::move(operationRegistry)) {}

            [[nodiscard]]
            bool supports(int choice) const {
                return registry.contains(choice);
            }

            [[nodiscard]]
            T calculate(
                int choice,
                const Core::Operands<T>& operands
            ) const {
                return registry.resolve(choice).execute(operands);
            }
        };

        template <typename T>
        class CalculatorApplication {
        private:
            CalculationService<T> service;
            Presentation::ConsoleInterface interface;

        public:
            CalculatorApplication(
                CalculationService<T> calculationService,
                Presentation::ConsoleInterface consoleInterface
            ) : service(std::move(calculationService)),
                interface(consoleInterface) {}

            int run() {
                while (true) {
                    interface.showMenu();

                    int choice{};

                    if (!interface.readChoice(choice)) {
                        return 0;
                    }

                    if (choice == static_cast<int>(
                        Core::OperationType::Exit
                    )) {
                        interface.displayExitMessage();
                        return 0;
                    }

                    if (!service.supports(choice)) {
                        interface.displayInvalidChoice();
                        continue;
                    }

                    Core::Operands<T> operands;

                    if (!interface.readOperands(operands)) {
                        return 0;
                    }

                    try {
                        const T result =
                            service.calculate(choice, operands);

                        interface.displayResult(result);
                    }
                    catch (const Core::ArithmeticException& error) {
                        interface.displayError(error);
                    }
                }
            }
        };

    }

}

int main() {
    using NumericType = double;

    auto registry =
        Calculator::Infrastructure::
        OperationFactory<NumericType>::createDefaultRegistry();

    Calculator::Application::CalculationService<NumericType>
        service(std::move(registry));

    Calculator::Presentation::ConsoleInterface
        interface(std::cin, std::cout);

    Calculator::Application::CalculatorApplication<NumericType>
        application(std::move(service), interface);

    return application.run();
}