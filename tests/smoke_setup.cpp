// Finite periodic equilibrium test for the CMake/OpenCL installation.
// Use the repository's default BENCHMARK defines.hpp (no interactive window).
#include "lbm.hpp"
#include "setup.hpp"
#include <cmath>

#ifndef BENCHMARK
#error "The smoke setup requires the default BENCHMARK configuration in src/defines.hpp."
#endif

void main_setup() {
	LBM lbm(16u, 16u, 16u, 0.1f);
	constexpr ulong steps = 4ull;
	lbm.run(steps, steps);
	lbm.rho.read_from_device();
	lbm.u.read_from_device();
	if(lbm.get_t()!=steps) print_error("Smoke test: incorrect step count.");
	for(ulong n=0ull; n<lbm.get_N(); n++) {
		const float rho=lbm.rho[n], ux=lbm.u.x[n], uy=lbm.u.y[n], uz=lbm.u.z[n];
		// Uniform stationary fluid should stay at equilibrium, including
		// when FP16S distribution storage is selected.
		if(!std::isfinite(rho)||!std::isfinite(ux)||!std::isfinite(uy)||!std::isfinite(uz)||
			std::fabs(rho-1.0f)>1.0e-3f||std::fabs(ux)>1.0e-3f||
			std::fabs(uy)>1.0e-3f||std::fabs(uz)>1.0e-3f)
			print_error("Smoke test: non-finite or non-equilibrium cell.");
	}
	print_info("FluidX3D smoke: PASS");
}
