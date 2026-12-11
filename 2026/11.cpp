#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <ranges>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Verifier.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Pass.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>
#include <llvm/Transforms/InstCombine/InstCombine.h>
#include <llvm/Transforms/Scalar.h>
#include <llvm/Transforms/Scalar/GVN.h>
#include <llvm/Transforms/Utils.h>

static const std::vector<std::string>& get() {
	static std::vector<std::string> out;

	if (out.empty()) {
		std::ifstream file(__FILE__ ".txt");
		std::string line;

		while (std::getline(file, line)) {
			if (!line.empty()) {
				out.emplace_back(std::move(line));
			}
		}
	}

	return out;
}

auto part1() {
	auto context = std::make_unique<llvm::LLVMContext>();
	auto builder = std::make_unique<llvm::IRBuilder<>>(*context);
	auto module = std::make_unique<llvm::Module>("Program", *context);

	auto main_type = llvm::FunctionType::get(builder->getInt32Ty(), false);
	auto main = llvm::Function::Create(main_type, llvm::Function::ExternalLinkage, "main", *module);
	auto entry = llvm::BasicBlock::Create(*context, "entry", main);
	builder->SetInsertPoint(entry);

	auto acc = builder->CreateAlloca(builder->getInt64Ty(), nullptr, "acc");
	builder->CreateStore(builder->getInt64(2026), acc);

	// Add in instructions
	for (const auto& inst : get()) {
		auto tokens = inst | std::views::drop(6) | std::views::split(' ') |
					  std::ranges::to<std::vector<std::string>>();

		auto cur = builder->CreateLoad(builder->getInt64Ty(), acc, "cur");

		llvm::BasicBlock* then_bb;
		llvm::BasicBlock* merge_bb;

		if (tokens.size() == 7) {
			assert(tokens[3][0] == 'i');

			// If statement
			then_bb = llvm::BasicBlock::Create(*context, "then", main);
			merge_bb = llvm::BasicBlock::Create(*context, "merge", main);

			llvm::Value* cond;
			if (tokens[5][0] == '>') {
				cond = builder->CreateICmpSGT(cur, builder->getInt64(std::atoll(tokens[6].data())));
			} else {
				cond = builder->CreateICmpSLT(cur, builder->getInt64(std::atoll(tokens[6].data())));
			}
			builder->CreateCondBr(cond, then_bb, merge_bb);
			builder->SetInsertPoint(then_bb);
		}

		llvm::Value* a;
		llvm::Value* b;
		if (tokens[0][0] == 'a') {
			a = cur;
			b = builder->getInt64(std::atoll(tokens[2].data()));
		} else {
			a = builder->getInt64(std::atoll(tokens[0].data()));
			b = cur;
		}

		llvm::Value* sum;

		if (tokens[1][0] == '-') {
			sum = builder->CreateSub(a, b, "sum");
		} else {
			sum = builder->CreateAdd(a, b, "sum");
		}

		builder->CreateStore(sum, acc);

		if (tokens.size() == 7) {
			builder->CreateBr(merge_bb);
			builder->SetInsertPoint(merge_bb);
		}
	}

	auto final_value = builder->CreateLoad(builder->getInt64Ty(), acc, "acc_val");
	auto printf_type = llvm::FunctionType::get(builder->getInt32Ty(), {builder->getPtrTy()}, true);
	auto printf = module->getOrInsertFunction("printf", printf_type);
	auto fmt = builder->CreateGlobalString("Part 1: %lld\n", "fmt");
	builder->CreateCall(printf, {fmt, final_value});

	builder->CreateRet(builder->getInt32(0));

	llvm::verifyFunction(*main, &llvm::errs());

	// Compile
	llvm::InitializeNativeTarget();
	llvm::InitializeNativeTargetAsmPrinter();

	llvm::Triple triple(llvm::sys::getDefaultTargetTriple());
	std::string err;

	auto target = llvm::TargetRegistry::lookupTarget(triple, err);
	if (!target) {
		llvm::errs() << err << '\n';
		return;
	}

	llvm::TargetOptions opts;
	auto target_machine =
		target->createTargetMachine(triple, "generic", "", opts, llvm::Reloc::PIC_);
	module->setTargetTriple(triple);
	module->setDataLayout(target_machine->createDataLayout());

	// Optimize
	llvm::LoopAnalysisManager LAM;
	llvm::FunctionAnalysisManager FAM;
	llvm::CGSCCAnalysisManager CGAM;
	llvm::ModuleAnalysisManager MAM;

	llvm::PassBuilder PB(target_machine);
	PB.registerModuleAnalyses(MAM);
	PB.registerCGSCCAnalyses(CGAM);
	PB.registerFunctionAnalyses(FAM);
	PB.registerLoopAnalyses(LAM);
	PB.crossRegisterProxies(LAM, FAM, CGAM, MAM);

	auto MPM = PB.buildPerModuleDefaultPipeline(llvm::OptimizationLevel::O2);
	MPM.run(*module, MAM);

	module->print(llvm::outs(), nullptr);

	// Really compile
	std::error_code errc;
	llvm::raw_fd_ostream dest("acc.o", errc, llvm::sys::fs::OF_None);
	if (errc) {
		llvm::errs() << errc.message() << '\n';
		return;
	}
	llvm::legacy::PassManager codegen;
	if (target_machine->addPassesToEmitFile(codegen, dest, nullptr,
											llvm::CodeGenFileType::ObjectFile)) {
		llvm::errs() << "Couldn't emit object file\n";
		return;
	}
	codegen.run(*module);
	dest.close();

	llvm::outs().flush();
	std::system("cc acc.o -o a.out && ./a.out");
}

struct Instr {
	std::int64_t c;
	char op;
	char exec;
	std::int64_t ec;
};

struct Interval {
	__int128 a, b; // [a;b]
	std::uint64_t cnt;
};

auto part2() {
	std::vector<Instr> instrs;

	for (const auto& inst : get()) {
		instrs.emplace_back(Instr{0});
		auto tokens = inst | std::views::drop(6) | std::views::split(' ') |
					  std::ranges::to<std::vector<std::string>>();

		if (tokens.size() == 7) {
			instrs.back().ec = std::atoll(tokens[6].data());
			instrs.back().exec = tokens[5][0];
		} else {
			instrs.back().exec = 0;
		}

		if (tokens[0][0] == 'a') {
			instrs.back().c = std::atoll(tokens[2].data());
			instrs.back().op = '+';
		} else {
			instrs.back().c = std::atoll(tokens[0].data());
			instrs.back().op = '-';
		}
	}

	std::vector<Interval> is;
	is.emplace_back(Interval{std::numeric_limits<std::int64_t>::min(),
							 std::numeric_limits<std::int64_t>::max(), 1});

	for (const auto& instr : instrs) {
		std::vector<Interval> next;

		const auto& transform = [&](Interval I) {
			if (I.b < I.a) {
				return;
			}
			if (instr.op == '+') {
				I.a = instr.c + I.a;
				I.b = instr.c + I.b;
			} else {
				I.a = instr.c - I.a;
				I.b = instr.c - I.b;

				std::swap(I.a, I.b);
			}
			next.emplace_back(I);
		};
		const auto& keep = [&](const Interval& I) {
			if (I.b < I.a) {
				return;
			}
			next.emplace_back(I);
		};

		for (const auto& I : is) {
			if (instr.exec == 0) {
				transform(I);
			} else if (instr.exec == '>') {
				transform(Interval{std::max(I.a, (__int128)instr.ec + 1), I.b, I.cnt});
				keep(Interval{I.a, std::min(I.b, (__int128)instr.ec), I.cnt});
			} else {
				transform(Interval{I.a, std::min(I.b, (__int128)instr.ec - 1), I.cnt});
				keep(Interval{std::max(I.a, (__int128)instr.ec), I.b, I.cnt});
			}
		}

		// Now concat intervals
		std::map<__int128, std::int64_t> sweep;
		for (auto& I : next) {
			sweep[I.a] += I.cnt;
			sweep[I.b + 1] -= I.cnt;
		}

		is.clear();

		// Reconstruct
		std::int64_t t = 0;
		__int128_t l = 0;
		for (const auto& [v, c] : sweep) {
			if (t > 0) {
				is.emplace_back(Interval{l, v - 1, static_cast<std::uint64_t>(t)});
			}

			t += c;
			l = v;
		}
	}

	std::uint64_t sum = 0;
	for (const auto& i : is) {
		if (i.a <= 2026 && 2026 <= i.b) {
			sum += i.cnt;
		}
	}

	std::cout << "Part 2: " << sum << '\n';
}

int main() {
	part1();
	part2();
}
