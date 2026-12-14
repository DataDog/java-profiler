---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 08:26:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 11 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (5 unique values: 54-64 cores)</summary>

```
1797254561 64
1797254566 59
1797254571 59
1797254576 59
1797254581 59
1797254586 59
1797254591 59
1797254596 59
1797254601 59
1797254606 59
1797254611 54
1797254616 54
1797254621 54
1797254626 54
1797254631 57
1797254636 57
1797254641 57
1797254646 57
1797254651 57
1797254656 57
```
</details>

---

