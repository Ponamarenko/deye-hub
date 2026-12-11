package ua.deyehub.shell

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.os.Bundle
import android.view.Gravity
import android.view.ViewGroup
import android.widget.Button
import android.widget.FrameLayout
import android.widget.TextView
import androidx.activity.ComponentActivity
import androidx.camera.core.CameraSelector
import androidx.camera.core.ImageAnalysis
import androidx.camera.core.ImageProxy
import androidx.camera.core.Preview
import androidx.camera.lifecycle.ProcessCameraProvider
import androidx.camera.view.PreviewView
import androidx.core.content.ContextCompat
import com.google.mlkit.vision.barcode.BarcodeScanner
import com.google.mlkit.vision.barcode.BarcodeScannerOptions
import com.google.mlkit.vision.barcode.BarcodeScanning
import com.google.mlkit.vision.barcode.common.Barcode
import com.google.mlkit.vision.common.InputImage
import java.util.concurrent.Executors

/**
 * Own camera scanner for the board QR code.
 * CameraX preview + bundled ML Kit barcode model: no Google Play services needed,
 * so the camera opens on any phone with the CAMERA permission.
 */
class QrScanActivity : ComponentActivity() {

    companion object {
        const val EXTRA_RESULT = "result"
        const val EXTRA_ERROR = "error"
        private const val PERMISSION_REQUEST = 21
    }

    private lateinit var preview: PreviewView
    private lateinit var hint: TextView
    private val analysis = Executors.newSingleThreadExecutor()
    private var scanner: BarcodeScanner? = null
    private var provider: ProcessCameraProvider? = null
    private var finished = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val root = FrameLayout(this)
        root.setBackgroundColor(Color.BLACK)

        preview = PreviewView(this)
        root.addView(
            preview,
            FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT
            )
        )

        hint = TextView(this)
        hint.text = "Наведи камеру на QR-код плати"
        hint.setTextColor(Color.WHITE)
        hint.textSize = 16f
        val hintParams = FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        )
        hintParams.gravity = Gravity.TOP or Gravity.CENTER_HORIZONTAL
        hintParams.topMargin = 96
        root.addView(hint, hintParams)

        val close = Button(this)
        close.text = "Закрити"
        val closeParams = FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        )
        closeParams.gravity = Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL
        closeParams.bottomMargin = 72
        close.setOnClickListener { finish() }
        root.addView(close, closeParams)

        setContentView(root)

        if (ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA) ==
            PackageManager.PERMISSION_GRANTED
        ) {
            startCamera()
        } else {
            requestPermissions(arrayOf(Manifest.permission.CAMERA), PERMISSION_REQUEST)
        }
    }

    override fun onRequestPermissionsResult(
        requestCode: Int,
        permissions: Array<String>,
        grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode != PERMISSION_REQUEST) return
        if (grantResults.isNotEmpty() && grantResults[0] == PackageManager.PERMISSION_GRANTED) {
            startCamera()
        } else {
            fail("Немає дозволу на камеру. Дозволь камеру в налаштуваннях Android.")
        }
    }

    private fun startCamera() {
        val future = ProcessCameraProvider.getInstance(this)
        future.addListener({
            try {
                val cameraProvider = future.get()
                provider = cameraProvider
                val previewUseCase = Preview.Builder().build()
                previewUseCase.setSurfaceProvider(preview.surfaceProvider)
                val analysisUseCase = ImageAnalysis.Builder()
                    .setBackpressureStrategy(ImageAnalysis.STRATEGY_KEEP_ONLY_LATEST)
                    .build()
                analysisUseCase.setAnalyzer(analysis) { proxy -> analyze(proxy) }
                cameraProvider.unbindAll()
                cameraProvider.bindToLifecycle(
                    this@QrScanActivity,
                    CameraSelector.DEFAULT_BACK_CAMERA,
                    previewUseCase,
                    analysisUseCase
                )
            } catch (e: Exception) {
                fail("Не вдалося відкрити камеру: " + (e.message ?: e.javaClass.simpleName))
            }
        }, ContextCompat.getMainExecutor(this))
    }

    private fun analyze(proxy: ImageProxy) {
        if (finished) {
            proxy.close()
            return
        }
        val media = proxy.image
        if (media == null) {
            proxy.close()
            return
        }
        val image = InputImage.fromMediaImage(media, proxy.imageInfo.rotationDegrees)
        var engine = scanner
        if (engine == null) {
            val options = BarcodeScannerOptions.Builder()
                .setBarcodeFormats(Barcode.FORMAT_QR_CODE)
                .build()
            engine = BarcodeScanning.getClient(options)
            scanner = engine
        }
        engine.process(image)
            .addOnSuccessListener { barcodes ->
                val raw = barcodes.firstOrNull { !it.rawValue.isNullOrBlank() }?.rawValue
                if (raw != null) ok(raw)
            }
            .addOnCompleteListener { proxy.close() }
    }

    private fun ok(raw: String) {
        if (finished) return
        finished = true
        runOnUiThread {
            setResult(RESULT_OK, Intent().putExtra(EXTRA_RESULT, raw))
            finish()
        }
    }

    private fun fail(text: String) {
        if (finished) return
        finished = true
        runOnUiThread {
            setResult(RESULT_CANCELED, Intent().putExtra(EXTRA_ERROR, text))
            finish()
        }
    }

    override fun onDestroy() {
        finished = true
        try { provider?.unbindAll() } catch (e: Exception) { }
        try { scanner?.close() } catch (e: Exception) { }
        analysis.shutdownNow()
        super.onDestroy()
    }
}
