<!-- header:start -->
<p align="center">
  <img src="assets/banner.png" alt="openfoam-viscous-work" width="100%">
</p>

<p align="center">
  <a href="https://github.com/ignaciofuertecarrasco/openfoam-viscous-work/actions/workflows/ci.yml"><img src="https://github.com/ignaciofuertecarrasco/openfoam-viscous-work/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/OpenFOAM-v2606-0b5394" alt="OpenFOAM v2606">
  <img src="https://img.shields.io/badge/C%2B%2B-fvOption-00599C?logo=cplusplus&logoColor=white" alt="C++ fvOption">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-16a34a" alt="license MIT"></a>
</p>

<p align="center">
  <sub>Part of <a href="https://ignaciofuertecarrasco.github.io/cax-portfolio/"><b>One turbine vane, the whole CAX chain</b></a>: twelve small open-source projects around one public turbine benchmark</sub><br>
  <sub><a href="https://github.com/ignaciofuertecarrasco/TurboAI">CFD</a> · <b>viscous work</b> · <a href="https://github.com/ignaciofuertecarrasco/turboai-surrogates">surrogates</a> · <a href="https://github.com/ignaciofuertecarrasco/turboai-shape-ml">shape ML</a> · <a href="https://github.com/ignaciofuertecarrasco/turboai-damage">damage</a> · <a href="https://github.com/ignaciofuertecarrasco/turboai-agent">agent</a> · <a href="https://github.com/ignaciofuertecarrasco/vane-thermomech">CAD → FEA → CAM</a> · <a href="https://github.com/ignaciofuertecarrasco/cax-components">components</a> · <a href="https://github.com/ignaciofuertecarrasco/vane-incidence">incidence</a> · <a href="https://github.com/ignaciofuertecarrasco/turboai-neural-operator">neural operator</a> · <a href="https://github.com/ignaciofuertecarrasco/turboai-multifidelity">multi-fidelity</a> · <a href="https://github.com/ignaciofuertecarrasco/turboai-agent-eval">agent evaluation</a></sub>
</p>
<!-- header:end -->

**A small OpenFOAM fvOption that adds viscous heating, the work of the viscous stresses, to the energy equation
of `rhoSimpleFoam`. I wrote it while computing heat-transfer boundary conditions for a transonic turbine vane,
where the term matters for the wall temperature.**

<!-- glance:start -->
## At a glance

| **0.35 → 0.884** | **up to 150 K** | **+26 %** | **~60 lines** |
|:-:|:-:|:-:|:-:|
| recovery factor (theory 0.892) | higher adiabatic wall temperature on the suction side | heat load into the vane once the term is in | of C++, no change to the solver |
<!-- glance:end -->


![adiabatic wall temperature and recovery factor with and without the term](images/viscous_work.png)

## Background

The total-energy equation of a viscous compressible flow contains the work of the viscous stresses,

```
∂(ρE)/∂t + ∇·(ρUH) = ∇·(τ·U) − ∇·q
```

In a boundary layer this term turns kinetic energy into heat near the wall. It is why an insulated wall in a fast
flow gets almost as hot as the total temperature: the recovery factor r = (T_aw − T) / (T0 − T) is about
Pr^(1/3) ≈ 0.89 for a turbulent boundary layer.

The energy equation solved by `rhoSimpleFoam` (OpenFOAM v2606, the version I used) does not include ∇·(τ·U).
For most aerodynamic work this is a reasonable simplification: in the case below the loss changed from 4.61 % to
4.56 % and the wall pressure by less than 0.4 %. It does matter if you need adiabatic wall temperatures or heat fluxes at high speed. For the VKI LS-89
cascade at 1600 K and exit Mach 0.9, I got:

| | default energy equation | with `viscousWork` | turbulent theory |
|---|---|---|---|
| recovery factor, suction side | 0.35 | 0.884 | 0.892 (Pr^(1/3)) |
| adiabatic wall temperature, rear suction side | ~1420 K | ~1580 K | |
| heat load into a vane wall at 1100 K | reference | +26 % | |

OpenFOAM also ships an fvOption, `viscousDissipation`, that adds the dissipation function τ:∇U. That is the form of
the term for an internal-energy equation. The energy equation of `rhoSimpleFoam` also transports the kinetic
energy K, so I added the full divergence ∇·(τ·U) instead; I have not compared the two options on this case.
Other solvers and versions may treat the term differently, so check the energy equation of the solver you use
before adding anything.

## Implementation

`viscousWork` is a run-time-selectable `fv::option` that adds the term as an explicit source to the energy variable
of the thermophysical model (h or e):

```cpp
// devRhoReff = -tau_eff (laminar + turbulent), hence div(tau_eff & U) = -div(devRhoReff & U)
const volVectorField tauU("tauU", -(turb.devRhoReff() & U));
eqn -= -fvc::div(tauU);      // fvOption sources sit on the right-hand side of EEqn == fvOptions(rho, he)
```

The effective stress includes the turbulent (Boussinesq) part, which is what you want for RANS.

## Checks

* Recovery factor 0.884 on the turbulent suction side, against 0.892 from Pr^(1/3). Near the leading edge, where the
  boundary layer is laminar, it sits close to Pr^(1/2).
* Stagnation-point heat transfer coefficient within 4 % of the Frössling correlation.
* Heat transfer coefficient within 2 % on a finer mesh.

These are consistency checks on one case, not a general validation. The aero-thermal workflow that uses the option
is in [TurboAI](https://github.com/ignaciofuertecarrasco/TurboAI); the resulting boundary conditions feed the
cooled-vane FEA in [vane-thermomech](https://github.com/ignaciofuertecarrasco/vane-thermomech).

## Quick start

Tested with OpenFOAM v2606 (openfoam.com).

```bash
cd turboaiFvOptions && wmake libso          # builds $FOAM_USER_LIBBIN/libturboaiFvOptions.so
```

In the case:

```c++
// system/controlDict
libs (turboaiFvOptions);

// system/fvOptions (or constant/fvOptions)
viscousWork { type viscousWork; active yes; }

// system/fvSchemes, divSchemes
div(tauU)       Gauss linear;
```

## Repository layout

```
openfoam-viscous-work/
├── turboaiFvOptions/
│   ├── viscousWork/viscousWork.{C,H}   the fvOption (energy source div(tau_eff & U))
│   └── Make/{files,options}            wmake build description
├── images/                             figure of this README
└── .github/workflows/ci.yml            compiles the library in the official OpenFOAM image
```

<!-- footer:start -->
## The series

| # | Project | Question |
|:-:|---|---|
| 1 | [TurboAI](https://github.com/ignaciofuertecarrasco/TurboAI) | OpenFOAM CFD of a transonic vane, checked against the wind tunnel, with a Python API |
| 2 | **openfoam-viscous-work** (this one) | Viscous heating in the rhoSimpleFoam energy equation, added as an fvOption |
| 3 | [turboai-surrogates](https://github.com/ignaciofuertecarrasco/turboai-surrogates) | How few CFD runs does a millisecond surrogate need? |
| 4 | [turboai-shape-ml](https://github.com/ignaciofuertecarrasco/turboai-shape-ml) | Gaussian processes or a graph network over blade shape? Design checked by CFD |
| 5 | [turboai-damage](https://github.com/ignaciofuertecarrasco/turboai-damage) | Where does a 0.4 mm defect hurt, and can a model tell without CFD? |
| 6 | [turboai-agent](https://github.com/ignaciofuertecarrasco/turboai-agent) | The toolbox as typed tools for an LLM agent (MCP) |
| 7 | [vane-thermomech](https://github.com/ignaciofuertecarrasco/vane-thermomech) | CAD → mesh → thermal, static and modal FEA of the cooled vane, CAM, ML data set |
| 8 | [cax-components](https://github.com/ignaciofuertecarrasco/cax-components) | CFD, FEA and a differentiable surrogate as Tesseract components |
| 9 | [vane-incidence](https://github.com/ignaciofuertecarrasco/vane-incidence) | What ±20° of off-design incidence does to loss, heat transfer and metal temperature |
| 10 | [turboai-neural-operator](https://github.com/ignaciofuertecarrasco/turboai-neural-operator) | Can a neural operator learn the whole flow field from the blade geometry alone? |
| 11 | [turboai-multifidelity](https://github.com/ignaciofuertecarrasco/turboai-multifidelity) | Many coarse-mesh runs and a few fine-mesh runs: how few fine runs are enough? |
| 12 | [turboai-agent-eval](https://github.com/ignaciofuertecarrasco/turboai-agent-eval) | How well do small local LLMs use simulation tools, and what does a harness add? |

Overview page: https://ignaciofuertecarrasco.github.io/cax-portfolio/

## License

MIT, see [LICENSE](LICENSE). The LS-89 geometry and measurements are from T. Arts et al., VKI TN-174 (1990).
<!-- footer:end -->
