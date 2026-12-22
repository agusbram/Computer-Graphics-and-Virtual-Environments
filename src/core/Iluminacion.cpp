// -----------------------------------------------------------------------------
// Iluminacion.cpp — buscar y enviar los uniforms de la escena (Práctico 09)
// -----------------------------------------------------------------------------

#include "core/Iluminacion.h"   // la declaración que se implementa acá

#include <iostream>             // std::cout: el informe de qué uniforms usa cada programa
#include <iterator>             // std::size: cuántos uniforms hay en la lista del informe
#include <utility>              // std::pair: (nombre del uniform, ubicación) para el informe

UniformsIluminacion buscar_uniforms_iluminacion(const Shader& programa,
                                                const std::string& nombre)
{
    // Los MISMOS nombres que declara iluminacion.glsl. Se buscan sin aviso
    // (false): que un programa no use alguno es normal (ver Iluminacion.h).
    UniformsIluminacion u;
    u.sol_dir       = programa.loc("uSolDir", false);
    u.sol_color     = programa.loc("uSolColor", false);
    u.ambiente      = programa.loc("uAmbiente", false);
    u.ojo           = programa.loc("uOjo", false);
    u.niebla_color  = programa.loc("uNieblaColor", false);
    u.visibilidad   = programa.loc("uVisibilidad", false);   // P09, Parte 4
    u.modo_suelo    = programa.loc("uModoSuelo", false);
    u.blinn_phong   = programa.loc("uBlinnPhong", false);
    u.gamma         = programa.loc("uGamma", false);         // P09, Parte 5 (los tres lo usan)
    u.halo          = programa.loc("uHalo", false);          // P09, opcional (los tres: la bruma)
    u.brillo_cielo  = programa.loc("uBrilloCielo", false);   // P09, día/noche paso 2 (solo el fondo)
    u.crepusculo    = programa.loc("uCrepusculo", false);    // P09, día/noche paso 3 (solo el fondo)
    u.estrellas     = programa.loc("uEstrellas", false);     // P09, día/noche paso 4 (solo el fondo)
    u.giro_estrellas = programa.loc("uGiroEstrellas", false); // ídem
    u.radio_tierra  = programa.loc("uRadioTierra", false);   // P09, opcional 3 (fondo y terreno.vs)

    // Informe: cuántos usa este programa y cuáles no. Reemplaza al aviso de
    // loc(): sirve para notar un nombre mal escrito sin repetir un aviso por
    // cada uniform que falta.
    const std::pair<const char*, int> todos[] = {
        {"uSolDir", u.sol_dir}, {"uSolColor", u.sol_color}, {"uAmbiente", u.ambiente},
        {"uOjo", u.ojo}, {"uNieblaColor", u.niebla_color},
        {"uVisibilidad", u.visibilidad},
        {"uModoSuelo", u.modo_suelo}, {"uBlinnPhong", u.blinn_phong},
        {"uGamma", u.gamma}, {"uHalo", u.halo}, {"uBrilloCielo", u.brillo_cielo},
        {"uCrepusculo", u.crepusculo}, {"uEstrellas", u.estrellas},
        {"uGiroEstrellas", u.giro_estrellas}, {"uRadioTierra", u.radio_tierra}};
    int usados = 0;
    std::string faltan;
    for (const auto& [n, ubicacion] : todos) {
        if (ubicacion != -1) {
            ++usados;
        } else {
            faltan += (faltan.empty() ? "" : ", ") + std::string(n);
        }
    }
    std::cout << "[luz]    " << nombre << ": usa " << usados << " de " << std::size(todos)
              << " uniforms de la escena";
    if (!faltan.empty()) {
        std::cout << " (no usa: " << faltan << ")";
    }
    std::cout << std::endl;
    return u;
}

void enviar_iluminacion(const Shader& programa, const UniformsIluminacion& u,
                        const Iluminacion& luz, const glm::vec3& ojo)
{
    // glProgramUniform* (dentro de set_uniform) no necesita el programa activo.
    // Los que valen -1 se ignoran en silencio (el programa no los usa).
    programa.set_uniform(u.sol_dir, luz.sol_dir);
    programa.set_uniform(u.sol_color, luz.sol_color);
    programa.set_uniform(u.ambiente, luz.ambiente);
    programa.set_uniform(u.ojo, ojo);
    programa.set_uniform(u.niebla_color, luz.niebla_color);
    programa.set_uniform(u.visibilidad, luz.visibilidad);
    programa.set_uniform(u.modo_suelo, luz.modo_suelo);
    programa.set_uniform(u.blinn_phong, luz.blinn_phong);
    programa.set_uniform(u.gamma, luz.gamma);             // P09, Parte 5
    programa.set_uniform(u.halo, luz.halo);               // P09, opcional (halo del sol)
    programa.set_uniform(u.brillo_cielo, luz.brillo_cielo);   // P09, día/noche paso 2
    programa.set_uniform(u.crepusculo, luz.crepusculo);       // P09, día/noche paso 3
    programa.set_uniform(u.estrellas, luz.estrellas);         // P09, día/noche paso 4
    programa.set_uniform(u.giro_estrellas, luz.giro_estrellas);   // ídem (mat3)
    programa.set_uniform(u.radio_tierra, luz.radio_tierra);       // P09, opcional 3 (curvatura)
}
