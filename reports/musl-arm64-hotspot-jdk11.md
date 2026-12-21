---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 11:29:06 EST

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
| CPU Cores (start) | 53 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 65 |
| Sample Rate | 1.08/sec |
| Health Score | 68% |
| Threads | 11 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 44-53 cores)</summary>

```
1797870208 53
1797870213 53
1797870218 53
1797870224 53
1797870229 45
1797870234 45
1797870239 44
1797870244 44
1797870249 44
1797870254 44
1797870259 44
1797870264 44
1797870269 44
1797870274 44
1797870279 44
1797870284 44
1797870289 44
1797870294 44
1797870299 51
1797870304 51
```
</details>

---

