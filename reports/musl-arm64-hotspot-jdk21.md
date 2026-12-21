---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 12:23:29 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 20-30 cores)</summary>

```
1797873193 30
1797873198 30
1797873203 30
1797873208 30
1797873213 30
1797873218 30
1797873223 30
1797873228 30
1797873233 25
1797873238 25
1797873243 25
1797873248 25
1797873253 25
1797873258 20
1797873263 20
1797873268 20
1797873273 20
1797873278 20
1797873283 20
1797873288 20
```
</details>

---

