---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 05:54:01 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 10 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 63-74 cores)</summary>

```
1797331782 63
1797331787 63
1797331792 63
1797331797 63
1797331802 63
1797331807 63
1797331812 72
1797331817 72
1797331822 72
1797331827 72
1797331832 72
1797331837 72
1797331842 74
1797331847 74
1797331852 74
1797331857 74
1797331862 74
1797331867 74
1797331872 74
1797331877 74
```
</details>

---

