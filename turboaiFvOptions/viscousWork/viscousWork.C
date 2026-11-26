#include "viscousWork.H"
#include "fvMatrices.H"
#include "fvcDiv.H"
#include "turbulentFluidThermoModel.H"
#include "basicThermo.H"
#include "addToRunTimeSelectionTable.H"

namespace Foam
{
namespace fv
{
    defineTypeNameAndDebug(viscousWork, 0);
    addToRunTimeSelectionTable(option, viscousWork, dictionary);
}
}


Foam::fv::viscousWork::viscousWork
(
    const word& name,
    const word& modelType,
    const dictionary& dict,
    const fvMesh& mesh
)
:
    fv::option(name, modelType, dict, mesh),
    UName_(coeffs_.getOrDefault<word>("U", "U"))
{
    // apply to the energy variable of the thermophysical model (e or h)
    const auto& thermo = mesh_.lookupObject<basicThermo>(basicThermo::dictName);
    fieldNames_.resize(1, thermo.he().name());
    fv::option::resetApplied();
    Info<< "    viscousWork: adding div(tau_eff & U) to " << fieldNames_[0] << endl;
}


void Foam::fv::viscousWork::addSup
(
    const volScalarField& rho,
    fvMatrix<scalar>& eqn,
    const label fieldi
)
{
    const auto& U = mesh_.lookupObject<volVectorField>(UName_);
    const auto& turb = mesh_.lookupObject<compressible::turbulenceModel>
    (
        turbulenceModel::propertiesName
    );

    // devRhoReff = -tau_eff, hence div(tau_eff & U) = -div(devRhoReff & U)
    const volVectorField tauU("tauU", -(turb.devRhoReff() & U));

    // fvMatrix sources sit on the right-hand side of "EEqn == fvOptions(rho, he)":
    // subtracting -S adds +S
    eqn -= -fvc::div(tauU);
}


bool Foam::fv::viscousWork::read(const dictionary& dict)
{
    if (fv::option::read(dict))
    {
        coeffs_.readIfPresent("U", UName_);
        return true;
    }
    return false;
}
