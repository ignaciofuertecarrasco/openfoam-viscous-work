/*---------------------------------------------------------------------------*\
Class
    Foam::fv::viscousWork

Description
    Work of the viscous (and modelled turbulent) stresses for energy equations written in
    total-energy form, as in rhoSimpleFoam / rhoPimpleFoam with he = e:

        div(phi, e) + div(phi, K + p/rho) - laplacian(alphaEff, e) = div(tau_eff & U)

    The solver's energy equation does not include the right-hand side. That is usually acceptable
    for aerodynamics, but without it the boundary layer loses its viscous heating and the adiabatic
    wall (recovery) temperature is much lower at high speed: about 40 % of the theoretical recovery
    for the transonic turbine cascade of this project. OpenFOAM's fvOption 'viscousDissipation' adds
    the dissipation function tau:grad(U), the form that belongs to an internal-energy equation;
    because this energy equation also transports K, the full divergence is used here.

    tau_eff = -devRhoReff() of the compressible turbulence model (Boussinesq stress).

Usage
    system/fvOptions:
        viscousWork
        {
            type        viscousWork;
            active      yes;
        }
    system/controlDict:  libs (turboaiFvOptions);
    system/fvSchemes:    div(tauU) Gauss linear;

\*---------------------------------------------------------------------------*/

#ifndef viscousWork_H
#define viscousWork_H

#include "fvOption.H"

namespace Foam
{
namespace fv
{

class viscousWork
:
    public fv::option
{
    //- Name of the velocity field
    word UName_;

public:

    TypeName("viscousWork");

    viscousWork
    (
        const word& name,
        const word& modelType,
        const dictionary& dict,
        const fvMesh& mesh
    );

    //- Compressible solvers: add div(tau_eff & U) to the energy equation
    virtual void addSup
    (
        const volScalarField& rho,
        fvMatrix<scalar>& eqn,
        const label fieldi
    );

    virtual bool read(const dictionary& dict);
};

} // End namespace fv
} // End namespace Foam

#endif
