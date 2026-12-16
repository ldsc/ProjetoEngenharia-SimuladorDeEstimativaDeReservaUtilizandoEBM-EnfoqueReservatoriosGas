#ifndef OIL_H
#define OIL_H

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <optional>

// Representa uma amostra de oleo armazenada no banco de dados, contendo
// suas propriedades geologicas e fisico-quimicas.
//
// Classe de dados pura (muitos getters/setters) - ver excecao ao limite de
// 150 linhas em convencoes do projeto. Dicionario de classes: Capitulo 4 da monografia.
//
// Nota sobre fidImage/msImage: o Capitulo 4 descreve esses atributos como
// "caminho das imagens de referencia dos cromatogramas" (fidImagePath/
// msImagePath, QString). Isso foi atualizado aqui para QByteArray (BLOB),
// por decisao de arquitetura registrada em convencoes do projeto: imagens de FID/MS
// ficam embutidas no .db, nunca como caminho de arquivo externo, para o
// banco permanecer portavel entre laboratorios.
class Oil
{
public:
    Oil() = default;

    // Nome nao vazio, tipo em validTypes() e status em validStatuses() -
    // comparacao exata, com caixa ("fresco" nao vale "Fresco").
    bool isValid() const;
    QString displayName() const;

    // Dominio de type/status - fonte unica de verdade (achado C2 da
    // auditoria): AddOilDialog, o CHECK da tabela oils (DatabaseManager),
    // a validacao do MergeService e isValid() leem daqui, nenhum repete a
    // lista. Sao dado persistido, nunca passar por tr(). Mudar uma lista
    // exige passo de migracao novo - banco existente guarda o CHECK antigo
    // no proprio DDL.
    static const QStringList &validTypes();
    static const QStringList &validStatuses();
    // "Pendente": amostra ainda sem classificacao manual (lote do TCC,
    // Fase 10). Valor de dominio, mas fora do cadastro de amostra nova.
    static const QString &pendingStatus();
    static bool isValidType(const QString &type);
    static bool isValidStatus(const QString &status);

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    QString name() const { return m_name; }
    void setName(const QString &name) { m_name = name; }

    QString country() const { return m_country; }
    void setCountry(const QString &country) { m_country = country; }

    QString basin() const { return m_basin; }
    void setBasin(const QString &basin) { m_basin = basin; }

    QString formation() const { return m_formation; }
    void setFormation(const QString &formation) { m_formation = formation; }

    // Um de validTypes() - "Natural" ou "Derramado"
    QString type() const { return m_type; }
    void setType(const QString &type) { m_type = type; }

    // Um de validStatuses() - "Fresco", "Biodegradado" ou "Pendente"
    QString status() const { return m_status; }
    void setStatus(const QString &status) { m_status = status; }

    int discoveryYear() const { return m_discoveryYear; }
    void setDiscoveryYear(int discoveryYear) { m_discoveryYear = discoveryYear; }

    // Profundidade de ocorrencia, em metros (quando disponivel).
    std::optional<double> depth() const { return m_depth; }
    void setDepth(std::optional<double> depth) { m_depth = depth; }

    // Grau API (quando disponivel).
    std::optional<double> apiGravity() const { return m_apiGravity; }
    void setApiGravity(std::optional<double> apiGravity) { m_apiGravity = apiGravity; }

    double latitude() const { return m_latitude; }
    void setLatitude(double latitude) { m_latitude = latitude; }

    double longitude() const { return m_longitude; }
    void setLongitude(double longitude) { m_longitude = longitude; }

    // Imagem do cromatograma de FID, armazenada como BLOB.
    QByteArray fidImage() const { return m_fidImage; }
    void setFidImage(const QByteArray &fidImage) { m_fidImage = fidImage; }

    // Imagem do cromatograma de massas (MS), armazenada como BLOB.
    QByteArray msImage() const { return m_msImage; }
    void setMsImage(const QByteArray &msImage) { m_msImage = msImage; }

    QDateTime createdAt() const { return m_createdAt; }
    void setCreatedAt(const QDateTime &createdAt) { m_createdAt = createdAt; }

private:
    int m_id = -1;
    QString m_name;
    QString m_country;
    QString m_basin;
    QString m_formation;
    QString m_type;
    QString m_status;
    int m_discoveryYear = 0;
    std::optional<double> m_depth;
    std::optional<double> m_apiGravity;
    double m_latitude = 0.0;
    double m_longitude = 0.0;
    QByteArray m_fidImage;
    QByteArray m_msImage;
    QDateTime m_createdAt;
};

#endif // OIL_H
