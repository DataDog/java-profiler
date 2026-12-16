---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 12:59:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 76 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 148 |
| Sample Rate | 2.47/sec |
| Health Score | 154% |
| Threads | 13 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 57-76 cores)</summary>

```
1797443606 76
1797443611 76
1797443616 76
1797443621 76
1797443626 76
1797443631 76
1797443636 76
1797443641 76
1797443646 67
1797443651 67
1797443656 67
1797443661 67
1797443666 69
1797443671 69
1797443676 69
1797443681 67
1797443686 67
1797443691 57
1797443696 57
1797443701 57
```
</details>

---

