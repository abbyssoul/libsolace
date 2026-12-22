#include "solace/array.hpp"
#include "solace/string.hpp"
#include "solace/version.hpp"

using namespace Solace;

namespace {

struct ConsumerDomain final : ErrorDomain {
	StringView name() const noexcept override { return "consumer"; }

	String message(int) const noexcept override { return makeString(StringLiteral{"consumer error"}); }
};

ConsumerDomain domain;
constexpr auto Category		= atom("client");
auto const	   Registration = registerErrorDomain(Category, domain);

}  // namespace

int
main(int argc, char** argv) {
	auto const version = getBuildVersion();
	if (!version.build.empty() || (argc == 2 && version.toString().view() != argv[1])) {
		return 1;
	}
	auto values			  = makeArrayOf<int>(1, 2).moveResult();
	values.slice(0, 1)[0] = 3;
	auto const& readOnly  = values;
	if (readOnly.slice(0, 1)[0] != 3) {
		return 2;
	}

	// This translation unit can initialize before the library's own domain registrations.
	auto const message = Error{Category, 1}.toString();
	if (!Registration || message.view() != "consumer error" || registerErrorDomain(Category, domain) != Registration) {
		return 3;
	}

	auto conflict = ConsumerDomain{};
	if (registerErrorDomain(Category, conflict) != 0) {
		return 4;
	}

	// Fill the registry in this isolated consumer process, never in the shared unit test process.
	for (uint32 i = 1; i <= 129; ++i) {
		auto const category = static_cast<AtomValue>(i);
		if (!registerErrorDomain(category, domain)) {
			if (i == 1 || findErrorDomain(category) || registerErrorDomain(Category, domain) != Registration) {
				return 5;
			}
			return Error{Category, 1}.toString().view() == "consumer error" ? 0 : 6;
		}
	}
	return 7;
}
