# ShaderixFrame 0.15.0-alpha.5

Mise à jour du 5 décembre 2026 pour Windows et Linux x64.

CyMCPSDK 0.8.0 fournit la découverte par catégories, le grep natif paginé et le
chaînage JavaScript embarqué. Code Mode et l’index documentaire à la demande sont
activés par défaut. Le guide IA, la référence MCP et les liens des manuels CyDoc
anglais/français suivent le dossier de l’application, y compris après déplacement.
Les contenus documentaires sont chargés uniquement lors de leur lecture.

Les profils d’accès, schémas, annulations, quotas et ressources privées restent
appliqués. `code_mode:false` et `documentation.enabled:false` conservent les modes
sans ces fonctions. Le build sans module reste possible avec
`CYMCP_BUILD_CODE_MODE=OFF`. Le transport stdio `--mcp-compact` expose le gateway ;
`--mcp` conserve les noms historiques et les schémas complets.

La session CyInsight appartient à l’application ; ses portées statiques ne
contiennent ni arguments, ni scripts, ni liens ou résultats. Les exemples et le
manuel anglais/français sont mis à jour. Voir [MCP.md](MCP.md) et
[assistant-config.example.json](assistant-config.example.json).

Le moteur d’installation CyInstaller 0.1.1 déjà distribué est conservé. Les
paquetages sont produits et vérifiés localement, sans GitHub Actions.

## English

This update enables embedded Code Mode and the lazy documentation index by default.
CyMCPSDK 0.8.0 adds categorized discovery, native paginated result grep and local
multi-API JavaScript chains. Access profiles, schemas, cancellation and resource
ownership remain enforced. Documentation links follow the application folder;
documents load only when requested. Both features retain explicit opt-outs.

Windows and Linux packages are built locally. CyInstaller 0.1.1 is retained.
This remains an alpha release; existing platform and plugin limitations apply.
