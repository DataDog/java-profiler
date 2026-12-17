---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 17:11:47 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 105 |
| Sample Rate | 1.75/sec |
| Health Score | 109% |
| Threads | 12 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797545202 64
1797545207 64
1797545212 64
1797545217 64
1797545222 64
1797545227 64
1797545232 64
1797545237 64
1797545242 64
1797545247 64
1797545252 64
1797545257 64
1797545262 64
1797545267 64
1797545272 64
1797545277 64
1797545282 64
1797545287 64
1797545292 64
1797545297 64
```
</details>

---

