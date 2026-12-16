---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 08:43:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 8 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (2 unique values: 32-64 cores)</summary>

```
1797428305 32
1797428310 32
1797428315 32
1797428320 32
1797428325 32
1797428330 32
1797428335 32
1797428340 32
1797428345 32
1797428350 32
1797428355 32
1797428360 32
1797428365 32
1797428370 32
1797428375 32
1797428380 64
1797428385 64
1797428390 64
1797428395 64
1797428400 64
```
</details>

---

