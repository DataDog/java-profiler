---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 16:50:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 51 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 51-58 cores)</summary>

```
1797457549 51
1797457554 51
1797457559 51
1797457564 51
1797457569 51
1797457574 51
1797457579 56
1797457584 56
1797457589 56
1797457594 56
1797457599 56
1797457604 56
1797457609 58
1797457614 58
1797457619 58
1797457624 58
1797457629 58
1797457634 58
1797457639 58
1797457644 58
```
</details>

---

