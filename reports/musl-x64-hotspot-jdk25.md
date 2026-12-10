---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 11:07:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 78 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 76-83 cores)</summary>

```
1796918591 78
1796918596 78
1796918601 78
1796918606 78
1796918611 78
1796918616 78
1796918621 76
1796918626 76
1796918631 76
1796918636 76
1796918641 79
1796918646 79
1796918651 81
1796918656 81
1796918661 81
1796918666 81
1796918671 81
1796918676 81
1796918681 81
1796918686 81
```
</details>

---

