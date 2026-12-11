---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 08:57:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 19 |
| CPU Cores (end) | 29 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 9 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 19-29 cores)</summary>

```
1796997191 19
1796997196 19
1796997201 19
1796997206 19
1796997211 19
1796997216 19
1796997221 24
1796997226 24
1796997231 29
1796997236 29
1796997241 29
1796997246 29
1796997251 29
1796997256 29
1796997261 29
1796997266 29
1796997271 29
1796997277 29
1796997282 29
1796997287 29
```
</details>

---

