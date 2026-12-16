---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 09:16:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 26 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 9 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (2 unique values: 26-46 cores)</summary>

```
1797430130 26
1797430135 26
1797430140 26
1797430145 26
1797430150 26
1797430155 26
1797430160 26
1797430165 26
1797430170 26
1797430175 26
1797430180 26
1797430185 26
1797430190 26
1797430195 46
1797430200 46
1797430205 46
1797430210 46
1797430215 46
1797430220 46
1797430225 46
```
</details>

---

