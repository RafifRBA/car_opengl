#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords; // BARU: Terima dari Vertex Shader

uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 lightColor;
uniform vec3 objectColor; // Fallback dari scene
uniform vec3 meshColor;   // Warna asli Mesh/Material dari MTL

// Properti material (Bermain dengan Fragment Shader -> Poin 2b)
uniform float materialShininess;
uniform vec3 materialSpecular;

// BARU: Sampler untuk membaca gambar tekstur yang di-bind oleh Mesh.h
uniform sampler2D texture_diffuse1; 
uniform bool hasTexture; // Apakah bagian mesh ini memiliki tekstur?

void main() {
    // Kalau mesh tidak punya tekstur, kita pakai warna diffuse bawaan material (.mtl) nya
    vec3 finalObjectColor = meshColor;
    
    // BARU: Ambil warna asli pixel dari file gambar tekstur (.png / .jpg)
    if (hasTexture) {
        vec4 texColor = texture(texture_diffuse1, TexCoords);
        if (texColor.a < 0.1) discard; // Culling untuk bayangan/bidang transparan
        finalObjectColor = texColor.rgb;
    }

    // 1. AMBIENT (Cahaya Lingkungan)
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * lightColor;
    
    // 2. DIFFUSE (Cahaya Pantulan Permukaan)
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;
    
    // 3. SPECULAR (Kilauan Cat/Bahan)
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), materialShininess); 
    // Menggunakan variabel materialSpecular untuk merepresentasikan warna/kekuatan pantulan
    vec3 specular = spec * lightColor * materialSpecular;
    
    // HASIL AKHIR: Gabungkan komponen Phong Model dengan warna asli Tekstur Mobil
    vec3 result = (ambient + diffuse + specular) * finalObjectColor;
    FragColor = vec4(result, 1.0);
}